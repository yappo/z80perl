import test,{after} from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {execute,comparePerl,save,observations,image,abi,ownershipInvariant} from './helpers.mjs';
import {ExecutionSession} from '../../build/m20/session.mjs';
const cases=JSON.parse(fs.readFileSync('tests/m20/loop-reference-cases.json'));
for(const c of cases)test('loop semantics: '+c.name,()=>{
 const code=c.status===0?0:c.stderr.includes('read-only')?50:51;
 const {r,o}=execute(c.name,c.source,{stdout:c.stdout,stderr:c.stderr,code});
 comparePerl(c.name,c.source,c.stdout,{abnormal:code!==0,stderr:c.stderr});
 observations.push({name:c.name,loops:o.loops,marks:o.marks});
});
const metadata={stage:'M20',symbols:abi,origin:image.origin,entry:image.entry};
function finish(s){while(s.status==='running')s.advance();return s.snapshot();}
for(const name of ['for-alias','for-captured-elements','return-restores-lexical','return-captured-iterator','nested-sub-next','sub-next-postwhile','sub-next-pending-value','for-redo-my','post-while-next-outer','for-undef-write','for-constant-assign'])test('loop ownership at every OP: '+name,()=>{
 const c=cases.find(c=>c.name===name),session=new ExecutionSession(metadata,image.binary,c.source),snapshots=[];
 session.start('compile');let o=finish(session);
 const constantBefore=Buffer.from(session.machine.memory.slice(abi.SV_BASE,abi.SV_END));
 while(!session.machine.done){
  session.start('op');o=finish(session);ownershipInvariant(o,o.valueStack);
  snapshots.push({op:o.currentOp,loops:o.loops,marks:o.marks,calls:o.calls,heap:o.heap,pool:o.pool});
 }
 assert.equal(o.stdout,c.stdout);assert.equal(o.stderr,c.stderr);
 assert.deepEqual(Buffer.from(session.machine.memory.slice(abi.SV_BASE,abi.SV_END)),constantBefore,'constants remain immutable');
 observations.push({name:'OP owners '+name,source:c.source,snapshots});
});
test('loop allocations plateau across repeated next redo and last',()=>{
 let previous;
 for(const n of [10,100,1000]){
  const source=`my $n=0; my @a=(1,2,3); while ($n<${n}) { $n++; for my $x (@a) { my $t="a"."b"; next if $x==1; last if $x==3; my $once=0; while (1) { if (!$once) { $once=1; redo; } last; } } } print $n;`;
  const {o}=execute('loop-plateau-'+n,source,{stdout:String(n),traceLimit:0,maxTstates:500000000});
  comparePerl('loop-plateau-'+n,source,String(n));
  const metric={pool:o.pool.highWater,heap:o.heap.highWater,loops:o.loops.highWaterBytes,marks:o.marks.highWater};
  if(previous)assert.deepEqual(metric,previous);previous=metric;
  observations.push({name:'loop plateau '+n,metric,tstates:o.tstates});
 }
});
for(const n of [14,15])test('loop frame boundary '+n,()=>{
 const source='for (1) {'.repeat(n)+'print "ok";'+'}'.repeat(n);
 const {o}=execute('loop-depth-'+n,source,{stdout:n===14?'ok':'',code:n===14?0:52,message:'Z80 loop stack capacity error'});
 assert.equal(o.loops.highWaterBytes,abi.LOOP_CAPACITY*abi.LOOP_FRAME);
 if(n===14)comparePerl('loop-depth-'+n,source,'ok');
});
for(const source of ['for (;;) {}','LOOP: while (1) { last LOOP; }','while (0) {} continue {}','do { print 1; } while 0;','for my $_ (1) {}'])test('reject deferred loop syntax: '+source,()=>{
 const s=new ExecutionSession(metadata,image.binary,source);s.start();const o=finish(s);
 assert.equal(o.status,'abnormal');assert.ok([22,23].includes(o.exitCode));assert.equal(o.traceCount,0);assert.equal(o.stdout,'');
});
test('compiler preserves all table bytes; runtime reuses only the heap overlap',()=>{
 const c=cases.find(c=>c.name==='for-captured-elements');const s=new ExecutionSession(metadata,image.binary,c.source);
 const allRanges=s.machine.options.writableRanges;
 s.machine.options.writableRanges=allRanges.filter(([a,b])=>a!==abi.HEAP_BASE||b!==abi.HEAP_END);
 s.machine.advance(20000000,m=>m.phase===1);
 assert.equal(s.machine.fault,null);assert.equal(s.machine.phase,1);
 assert.deepEqual(s.machine.memory.slice(abi.POOL_BASE,abi.M14_TABLES_END),image.binary.slice(abi.POOL_BASE-image.origin,abi.M14_TABLES_END-image.origin));
 s.machine.options.writableRanges=allRanges;s.start();const o=finish(s);
 assert.equal(o.status,'normal');assert.equal(o.stdout,c.stdout);
 assert.deepEqual(s.machine.memory.slice(abi.M20_LOOP_CODE_START,abi.M20_LOOP_CODE_END),image.binary.slice(abi.M20_LOOP_CODE_START-image.origin,abi.M20_LOOP_CODE_END-image.origin));
 observations.push({name:'compiler/runtime region lifetimes',compileTablesUnchanged:true,runtimeHeapBytes:o.heap.highWater});
});
test('loop tree edges are acyclic and expose iteration and exit nodes',()=>{
 for(const source of ['for (1,2) { print $_; }','print $_ for (1,2);','{ print 1; }','while (0) { print 1; }']){
  const session=new ExecutionSession(metadata,image.binary,source);session.start('compile');const o=finish(session);
  assert.equal(o.status,'paused');const visited=new Set();
  function walk(id,path=new Set()){
   if(!id)return;assert.ok(!path.has(id),'cycle in tree edges');
   visited.add(id);const next=new Set(path);next.add(id);const op=o.ops[id-1];walk(op.child,next);walk(op.sibling,next);
  }
  walk(o.root);
  for(const op of o.ops.filter(op=>[65,66,67].includes(op.kind))){assert.ok(visited.has(op.id),'loop OP visible in tree');assert.ok(op.line>=1,'loop OP preserves source line');}
 }
});
after(()=>save('loops'));
