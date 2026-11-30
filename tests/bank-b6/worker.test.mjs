// Exercise the actual bundled worker protocol in an isolated Node context.
// This does not upload a file or bypass browser permission checks.
import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import vm from 'node:vm';
import {transformSync} from 'esbuild';
import {setTimeout as delay} from 'node:timers/promises';
import {imageText,metadata,source,PerlComputer} from './fixture.mjs';
import {opName} from '../../web/op-name.mjs';
import {sampleCpuBus} from '../../web/deck-bus.mjs';
import {historyState,instructionTrace} from '../../web/deck-cpu-trace.mjs';
const deadline=Number(process.env.BANK_WORKER_TEST_DEADLINE_MS??60000);
if(!Number.isSafeInteger(deadline)||deadline<1000||deadline>600000)throw Error('Invalid Worker test host deadline');

function worker({manual=false, script='worker.js'}={}){
  const messages=[],timers=new Set();
  const enqueue=fn=>{if(manual){timers.add(fn);return fn;}const id=setTimeout(()=>{timers.delete(id);fn();},0);timers.add(id);return id;};
  class TestMessageChannel {
    constructor(){this.port1={onmessage:null};this.port2={postMessage:data=>enqueue(()=>this.port1.onmessage?.({data}))};}
  }
  const base = 'https://example.test/z80perl/';
  const assets = new Map([[base+'runtime.json',JSON.stringify(metadata)], [base+'image.json',imageText]]);
  const context=vm.createContext({URL,onmessage:null,postMessage:m=>messages.push(structuredClone(m)),
    fetch:async url=>new Response(assets.get(url.href), {status:assets.has(url.href)?200:404}),
    crypto,performance:manual?{now:()=>0}:performance,TextEncoder,TextDecoder,Uint8Array,Uint16Array,Uint32Array,DataView,structuredClone,
    MessageChannel:TestMessageChannel,setTimeout:enqueue,
    clearTimeout:id=>{if(!manual)clearTimeout(id);timers.delete(id);}});
  // vm.Script runs a classic script. Supply the deployed module URL explicitly.
  const {code} = transformSync(fs.readFileSync('build/web/'+script,'utf8'), {
    define:{'import.meta.url':JSON.stringify(base+script)},
  });
  new vm.Script(code).runInContext(context);
  return {messages,send:data=>context.onmessage({data}),close:()=>{if(!manual)for(const t of timers)clearTimeout(t);timers.clear();},
    turn:()=>{const fn=timers.values().next().value;if(fn){timers.delete(fn);fn();}},
    async wait(predicate){
      let lastProgress=performance.now();
      let observed;
      while(true){
        const found=messages.find(predicate);
        if(found)return found;
        const err=messages.find(m=>m.type==='error');
        if(err)throw Error(err.message);
        const latest=messages.findLast(m=>m.type==='snapshot');
        const result=latest?.result;
        if(['timeout','abnormal','fault'].includes(result?.status))
          throw Error('Worker terminated before the expected state: '+JSON.stringify(result));
        if(latest && (!observed || latest.job!==observed.job || result.tstates>observed.result.tstates)){
          lastProgress=performance.now();
          observed=latest;
        }
        if(performance.now()-lastProgress>=deadline)
          throw Error('Worker made no progress: '+JSON.stringify({deadline,status:result?.status,tstates:result?.tstates}));
        await delay(10);
      }
    }};

}

test('worker new, compile, boundary, save, restore and resume retain the shared machine state',async()=>{
  const w=worker(),start=performance.now();try{
    await w.send({type:'init'});assert(w.messages.some(m=>m.type==='ready'));
    // M40 already needs 32,173,782 T-states for this input including shutdown.
    // This test covers Worker state transitions, not the guest timeout limit.
    await w.send({type:'new',job:1,sources:[source('print "worker";')],ramPages:64,maxTstates:50_000_000,mode:'compile'});
    const compiled=await w.wait(m=>m.type==='snapshot'&&m.result.pauseReason==='compile');assert.equal(compiled.result.stdout,'');
    assert(compiled.result.latestCompiledOp);
    const literal=compiled.result.ops.find(op=>op.kind===1);
    await w.send({type:'inspect-op',job:1,ticket:8,op:literal,tstates:compiled.result.tstates});
    const detail=w.messages.at(-1);
    assert.equal(detail.type,'op-detail');
    assert.equal(detail.ticket,8);
    assert.deepEqual(detail.detail.fields,[['定数','"worker"']]);
    assert.equal(detail.detail.active,false);
    console.log(JSON.stringify({workerStage:'compiled',tstates:compiled.result.tstates,wallMilliseconds:performance.now()-start,maxStallMilliseconds:deadline}));
    await w.send({type:'resume',job:1,mode:'boundary'});
    await w.wait(m=>m.type==='snapshot'&&m.result.pauseReason==='boundary');
    await w.send({type:'save',job:1});const saved=await w.wait(m=>m.type==='saved');
    await w.send({type:'view',job:1,view:{unitId:compiled.result.selectedUnit.id}});
    assert.equal(w.messages.at(-1).result.latestCompiledOp,null);
    await w.send({type:'resume',job:1,mode:'run'});
    assert(w.messages.at(-1).result.latestCompiledOp);
    const original=await w.wait(m=>m.type==='snapshot'&&m.job===1&&m.result.status==='normal');
    assert(original.result.ops.some(op=>op.id===original.result.activeOp.id));assert.equal(original.result.latestCompiledOp,null);
    await w.send({type:'restore',job:2,saved:saved.saved});
    const restored=await w.wait(m=>m.type==='snapshot'&&m.job===2);assert.equal(restored.result.status,'paused');assert.equal(restored.result.stdout,'');
    await w.send({type:'resume',job:2,mode:'run'});const resumed=await w.wait(m=>m.type==='snapshot'&&m.job===2&&m.result.status==='normal');
    assert.deepEqual(resumed.result,original.result);assert.equal(resumed.result.stdout,'worker');
    console.log(JSON.stringify({workerStage:'resumed',tstates:resumed.result.tstates,wallMilliseconds:performance.now()-start,maxStallMilliseconds:deadline}));
  }finally{w.close();}
});

test('a new job supersedes pending initialization and stale commands cannot advance it',async()=>{
  const w=worker();try{
    await w.send({type:'init'});
    const first=w.send({type:'new',job:1,sources:[source('print "old";')],mode:'compile'});
    const second=w.send({type:'new',job:2,sources:[source('print "new";')],mode:'tstate'});
    await Promise.all([first,second]);
    const r=await w.wait(m=>m.type==='snapshot'&&m.job===2&&m.result.status==='paused');assert.equal(r.result.tstates,1);
    assert(!w.messages.some(m=>m.type==='snapshot'&&m.job===1));
    const count=w.messages.length;await w.send({type:'resume',job:1,mode:'run'});assert.equal(w.messages.length,count);
    await w.send({type:'reset',job:2});assert.equal(w.messages.at(-1).result.tstates,0);
  }finally{w.close();}
});

// Hold host time fixed so the T-state bound, rather than a slow test host,
// determines the turn. Real elapsed-time and browser responsiveness are
// separate measurements; this checks the actual Worker command protocol.
test('worker batches at most 100000 T-states and accepts pause before the next turn',async()=>{
 const w=worker({manual:true});try{
  await w.send({type:'init'});
  await w.send({type:'new',job:1,sources:[source('my $n=0;while($n<100){$n++;}print $n;')],mode:'run'});
  w.turn();
  await w.send({type:'pause',job:1});
  const paused=w.messages.at(-1).result;
  assert.equal(paused.status,'paused');assert.equal(paused.tstates,100000);
  w.turn();await w.send({type:'view',job:1});assert.equal(w.messages.at(-1).result.tstates,100000);
  await w.send({type:'resume',job:1,mode:'tstate'});w.turn();
  assert.equal(w.messages.at(-1).result.tstates,100001);
  assert.equal(w.messages.at(-1).result.status,'paused');
  await w.send({type:'stop',job:1});w.turn();
  assert.equal(w.messages.at(-1).result.status,'stopped');
 }finally{w.close();}
});

test('worker carries separate media and stdin through new, export and restore',async()=>{
 const w=worker({manual:true});try{
  await w.send({type:'init'});
  const storageBytes=Uint8Array.of(0,255,19),stdinBytes=Uint8Array.of(255,0,20);
  await w.send({type:'new',job:1,sources:[source('print 1;')],storageBytes,stdinBytes,storageReadOnly:true,mode:'boundary'});w.turn();
  assert.equal(w.messages.at(-1).result.storage.capacity,3);assert.equal(w.messages.at(-1).result.stdin.length,3);
  await w.send({type:'storage-export',job:1});assert.deepEqual(w.messages.at(-1).bytes,storageBytes);
  await w.send({type:'save',job:1});const saved=w.messages.at(-1).saved;assert(saved);
  await w.send({type:'restore',job:2,saved});
  const r=w.messages.find(m=>m.type==='restored');assert.deepEqual(r.storageBytes,storageBytes);assert.deepEqual(r.stdinBytes,stdinBytes);assert.equal(r.storageReadOnly,true);
  await w.send({type:'resume',job:2,mode:'run'});await w.send({type:'storage-export',job:2});assert.equal(w.messages.at(-1).type,'error');assert.match(w.messages.at(-1).message,/Pause/);
 }finally{w.close();}
});

test('a queued turn from before resume cannot execute the replacement command',async()=>{
 const w=worker({manual:true});try{
  await w.send({type:'init'});
  await w.send({type:'new',job:1,sources:[source('print "foo\\n";')],mode:'run'});
  await w.send({type:'resume',job:1,mode:'tstate'});
  w.turn(); // The original run turn was posted before resume invalidated it.
  await w.send({type:'view',job:1});assert.equal(w.messages.at(-1).result.tstates,0);
  w.turn();assert.equal(w.messages.at(-1).result.tstates,1);
  assert.equal(w.messages.at(-1).result.pauseReason,'tstate');
  await w.send({type:'resume',job:1,mode:'run'});
  await w.send({type:'reset',job:1});w.turn();
  await w.send({type:'view',job:1});assert.equal(w.messages.at(-1).result.tstates,0);
  assert.equal(w.messages.at(-1).result.status,'ready');
 }finally{w.close();}
});

test('the projection samples the bus without reading an I/O device a second time', () => {
  const addr = 0x1234;
  const memory = {read(address) { assert.equal(address,addr); return 0xa5; }};
  const sample = signals => sampleCpuBus({memory,readLatch:0x42,pins:{addr,dataOut:null,...signals}}).data;
  assert.equal(sample({mreq:true,rd:true}),0xa5);
  assert.equal(sample({iorq:true,rd:true}),0x42);
  assert.equal(sample({mreq:true,wr:true,dataOut:0}),0);
  assert.equal(sample({iorq:true,wr:true,dataOut:0x37}),0x37);
  assert.equal(sample({}),0xff);
});

test('CPU history counts prefixed instructions once across T-state slices and ring wrap', () => {
  const machine = new PerlComputer();
  // LD IX,1234h; INC A; DEC A; NOP; HALT
  machine.memory.load(0x8000,0,Uint8Array.of(0xdd,0x21,0x34,0x12,0x3c,0x3d,0,0x76));
  const trace = instructionTrace(machine,4);
  machine.instructionObserver = trace;
  while (!machine.done) machine.advance(1);
  assert.equal(trace.count,5);
  const saved = trace.history();
  const states = Array.from({length:saved.length},(_,i) => historyState(saved,i));
  assert.equal(saved.first,2);
  assert.deepEqual(states.map(s=>s.startPc),[4,5,6,7]);
  assert.deepEqual(states.slice(0,2).map(s=>s.registers.af>>>8),[1,0]);
  assert.ok(states.every(s=>s.registers.ix===0x1234));
  assert.ok(trace.frame().changes & (1<<2));
  assert.equal(trace.frame().changes,0);
});

test('the projection runs while waiting for keys and emits each slide body only once', async () => {
  const {gunzipSync} = await import('node:zlib');
  const w = worker({script:'projection-worker.js'});
  try {
    const saved = gunzipSync(fs.readFileSync('build/web/projection-start.gz')).toString();
    await w.send({type:'start',saved});
    const title = await w.wait(m => m.type === 'slide');
    assert.match(title.line,/^0\t\d+\ttitle\t/);
    assert.match(title.line,/は誰が作ってもよい/);
    const tree = (await w.wait(m => m.result?.tree?.complete)).result.tree;
    assert.ok(tree.ops.some(op => opName(op) === 'PRINT'));
    assert.ok(!tree.ops.some(op => ['TIME','SPRINTF'].includes(opName(op))));
    const sourceLines = fs.readFileSync('web/projection.pl','utf8').split('\n');
    const timerLines = new Set();
    let inTimer = false;
    sourceLines.forEach((line,i) => {
      if (line.trim() === '# begin timer') inTimer = true;
      else if (line.trim() === '# end timer') inTimer = false;
      else if (inTimer) timerLines.add(i+1);
    });
    assert.ok(timerLines.size > 0);
    assert.deepEqual(tree.ops.filter(op => timerLines.has(op.line)).map(op => [opName(op),op.line]),[]);
    const idle = await w.wait(m => m.type === 'snapshot' && m.result.waitingForKey && w.messages.indexOf(m) > w.messages.indexOf(title));
    assert.ok(Number.isInteger(idle.result.shadowRegisters.a));
    assert.ok(Number.isInteger(idle.result.bus.data) && idle.result.bus.data >= 0 && idle.result.bus.data <= 255);
    assert.equal(typeof idle.result.bus.pins.mreq,'boolean');
    await w.wait(m => m.type === 'snapshot' && m.result.waitingForKey && m.result.tstates > idle.result.tstates &&
      m.result.traceCount > idle.result.traceCount && m.result.registers.pc !== idle.result.registers.pc);
    assert.equal(w.messages.filter(m => m.type === 'slide').length,1);
    await w.send({type:'frame-clock',visible:true});
    let clock = await w.wait(m=>m.type==='cpu' && m.paced);
    for (let i=0; i<3; i++) {
      const before = w.messages.length;
      await w.send({type:'cpu-frame'});
      const step = await w.wait(m=>m.type==='cpu' && w.messages.indexOf(m)>=before);
      assert.equal(step.cpu.count,clock.cpu.count+1);
      clock = step;
    }
    await w.send({type:'cpu-history'});
    const {history} = await w.wait(m=>m.type==='cpu-history');
    const last = historyState(history,history.length-1);
    assert.equal(last.count,clock.cpu.count);
    assert.equal(last.registers.pc,clock.cpu.registers.pc);
    await w.send({type:'key',key:'>'});
    const second = await w.wait(m => m.type === 'slide' && m.line.startsWith('1\t'));
    assert.match(second.line,/なぜ Z80 なのか/);
    assert.ok(w.messages.some(m => m.type === 'snapshot' && m.result.activeOp && !m.result.waitingForKey));
    await w.send({type:'key',key:'<'});
    const back = await w.wait(m => m.type === 'slide' && w.messages.indexOf(m) > w.messages.indexOf(second));
    assert.equal(back.line.slice(0,-1).split('\t').at(-1),'');
    assert.match(back.line,/^0\t\d+\ttitle\t/);
  } finally { w.close(); }
});

test('the presenter can request live previews from a separate idle guest', async () => {
  const {gunzipSync} = await import('node:zlib');
  const w = worker({script:'projection-worker.js'});
  try {
    const saved = gunzipSync(fs.readFileSync('build/web/projection-start.gz')).toString();
    await w.send({type:'start',saved,previewOnly:true});
    await w.wait(m => m.type === 'slide');
    await w.send({type:'jump',page:1});
    await w.wait(m => m.type === 'slide' && m.line.startsWith('1\t'));
    await w.send({type:'preview'});
    await w.wait(m => m.type === 'preview-end');
    assert.deepEqual(w.messages.filter(m => m.type === 'preview').map(m => [m.page,m.index,m.name]),
      [[1,2,'runtime'],[1,3,'section-machine']]);
    assert.ok(!w.messages.some(m => m.type === 'cpu' || m.type === 'snapshot'));
  } finally { w.close(); }
});

test('jump to the closing slide, run edited Perl, then halt the projection CPU on die', async () => {
  const {gunzipSync} = await import('node:zlib');
  const w = worker({script:'projection-worker.js'});
  try {
    const saved = gunzipSync(fs.readFileSync('build/web/projection-start.gz')).toString();
    await w.send({type:'start',saved});
    const first = await w.wait(m => m.type === 'slide');
    const last = Number(first.line.split('\t')[1]);
    await w.send({type:'jump',page:last});
    const slide = await w.wait(m => m.type === 'slide' && m.line.includes('\tclosing\t'));
    assert.equal(Number(slide.line.split('\t')[0]),last);
    assert.equal(slide.line.split('\t')[6],'1');
    await w.send({type:'closing',code:'print "clock\\t甲\\n末尾";'});
    const edited = await w.wait(m => m.type === 'closing-result');
    assert.equal(edited.text,'clock\t甲\n末尾');
    await w.send({type:'closing',code:"die 'hello!'"});
    const halt = await w.wait(m => m.type === 'halt');
    assert.match(halt.text,/hello!/);
    assert.equal(halt.cpu.halted,true);
    assert.ok(halt.exitCode > 0);
    const count = w.messages.length;
    await w.send({type:'frame-clock',visible:false});
    await w.send({type:'jump',page:0});
    await w.send({type:'cpu-frame'});
    await delay(50);
    assert.equal(w.messages.length,count);
  } finally { w.close(); }
});

test('READ and TIME remain visible outside the marked input and timer code', async () => {
  const w = worker({script:'projection-worker.js'});
  try {
    const script = [
      'print "テスト開始\\n";', 'my $key;', 'while (!read(STDIN, $key, 1)) {}',
      'print "入力待ち\\n";', '# begin key wait', 'while (!read(STDIN, $key, 1)) {}', '# end key wait',
      'print time;', '# begin timer', 'print time;', '# end timer'
    ].join('\n');
    await w.send({type:'start',source:new TextEncoder().encode(script)});
    const readAt = line => m => m.type === 'snapshot' && m.result.activeOp?.line === line && opName(m.result.activeOp) === 'READ';
    assert.equal((await w.wait(readAt(3))).result.waitingForKey,false);
    await w.send({type:'key',key:'>'});
    assert.equal((await w.wait(readAt(6))).result.waitingForKey,true);
    const tree = w.messages.find(m => m.result?.tree?.complete).result.tree;
    const reads = tree.ops.filter(op => opName(op) === 'READ');
    assert.deepEqual(reads.map(op => op.line),[3]);
    assert.deepEqual(tree.ops.filter(op => opName(op) === 'TIME').map(op => op.line),[8]);
    assert.equal(w.messages.filter(m => m.result?.tree?.complete).length,1);
  } finally { w.close(); }
});

test('a projected example publishes its own OP tree and follows it through execution', async () => {
  const w = worker();
  try {
    await w.send({type:'init',deck:true});
    await w.send({type:'new',job:1,deck:true,withTree:true,mode:'compile',sources:[source('print "hello, YAPC!\\n";','hello.pl')]});
    await w.wait(m => m.result?.pauseReason === 'compile');
    const tree = w.messages.find(m => m.result?.tree?.complete).result.tree;
    assert.equal(tree.name,'hello.pl');
    const print = tree.ops.find(op => opName(op) === 'PRINT');
    const child = tree.ops.find(op => op.id === print.child);
    assert.equal(opName(child),'CONST');
    assert.equal(child.preview,'"hello, YAPC!\\n"');
    for (;;) {
      const count = w.messages.length;
      await w.send({type:'resume',job:1,mode:'op'});
      const stop = await w.wait(m => w.messages.indexOf(m)>=count && ['paused','normal'].includes(m.result?.status));
      if (stop.result.status === 'normal') {
        assert.equal(stop.result.line,'hello, YAPC!\n');
        break;
      }
    }
    assert.ok(w.messages.some(m => m.result?.activeOp?.id === print.id));
    assert.equal(w.messages.filter(m => m.result?.tree?.complete).length,1);
  } finally { w.close(); }
});
