// Exercise the actual bundled worker protocol in an isolated Node context.
// This does not upload a file or bypass browser permission checks.
import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import vm from 'node:vm';
import {setTimeout as delay} from 'node:timers/promises';
import {imageText,metadata,source} from './fixture.mjs';
const deadline=Number(process.env.BANK_WORKER_TEST_DEADLINE_MS??60000);
if(!Number.isSafeInteger(deadline)||deadline<1000||deadline>600000)throw Error('Invalid Worker test host deadline');

function worker({manual=false}={}){
  const messages=[],timers=new Set();
  const enqueue=fn=>{if(manual){timers.add(fn);return fn;}const id=setTimeout(()=>{timers.delete(id);fn();},0);timers.add(id);return id;};
  class TestMessageChannel {
    constructor(){this.port1={onmessage:null};this.port2={postMessage:data=>enqueue(()=>this.port1.onmessage?.({data}))};}
  }
  const context=vm.createContext({onmessage:null,postMessage:m=>messages.push(structuredClone(m)),
    fetch:async url=>new Response(url==='./runtime.json'?JSON.stringify(metadata):imageText),
    crypto,performance:manual?{now:()=>0}:performance,TextEncoder,TextDecoder,Uint8Array,Uint16Array,Uint32Array,DataView,structuredClone,
    MessageChannel:TestMessageChannel,setTimeout:enqueue,
    clearTimeout:id=>{if(!manual)clearTimeout(id);timers.delete(id);}});
  new vm.Script(fs.readFileSync('build/web/worker.js','utf8')).runInContext(context);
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
