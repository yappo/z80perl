import test,{after} from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession} from '../../build/m20/session.mjs';
import {runSource,inspectResult} from '../../build/m20/tools.mjs';
import {image,abi,save,observations} from './helpers.mjs';
const metadata={stage:'M20',symbols:abi,origin:image.origin,entry:image.entry,perl:'5.44.0',binarySha256:'test-image'};
function finish(s){while(s.status==='running')s.advance();return s.snapshot();}
test('Node portable session and CLI observe identical stdout stderr and termination',()=>{
 for(const source of ["warn 'x';print 'ok';",'my $n=0;while($n<3){warn $n,"\\n";$n++;}',"if(1){die 'hello'}print 'never';",'warn 1/0;',
  'sub f{my $x=7;return "x=$x";}print f();','sub f{my $x=1;missing();}f();','sub f{die "hello";}f();']){
  const s=new ExecutionSession(metadata,image.binary,source,{sliceTstates:31});s.start();const r=finish(s),cli=inspectResult(runSource(source,{image}));
  for(const k of ['stdout','stderr','exitCode','ops','trace','pads','globals','tstates','scopeBytes','temporaries','functions','calls'])assert.deepEqual(r[k],cli[k],k);
  observations.push({kind:'portable session under Node',source,status:r.status,stdout:r.stdout,stderr:r.stderr,exitCode:r.exitCode,tstates:r.tstates});
 }
});
test('step through WARN, following PRINT and terminal DIE with complete OP graph',()=>{
 const source="warn 'w',1+2;print 'p';die 'd';print 'unreachable';";
 const s=new ExecutionSession(metadata,image.binary,source);s.start('compile');let r=finish(s);
 assert.equal(r.stdout,'');assert.equal(r.stderr,'');assert.equal(r.traceCount,0);
 const graph=r.ops;const ids=new Set(graph.map(o=>o.id));
 for(const op of graph)for(const edge of ['next','child','sibling'])assert.ok(!op[edge]||ids.has(op[edge]),`${op.id} ${edge}`);
 assert.equal(graph.filter(o=>o.kind===abi.OP_MARK).length,5);
 const warn=graph.find(o=>o.kind===abi.OP_WARN),die=graph.find(o=>o.kind===abi.OP_DIE);
 const afterWarn=warn.next;
 const steps=[];
 for(let i=0;i<20;i++){
  s.start('op');r=finish(s);steps.push({op:r.currentOp,status:r.status,stdout:r.stdout,stderr:r.stderr,valueStack:r.valueStack,temporaries:r.temporaries.length});
  if(r.status==='abnormal')break;
  if(r.currentOp===warn.id){assert.equal(r.stderr,'');assert.equal(r.valueStack.length,2);assert.equal(r.temporaries.length,0);assert.ok(r.valueStack.every(id=>id<=256));}
  if(r.currentOp===afterWarn){assert.equal(r.stderr,'w3 at case.pl line 1.\n');assert.equal(r.stdout,'');assert.deepEqual(r.valueStack,[]);assert.equal(r.temporaries.length,0);}
  if(r.currentOp===die.id){assert.equal(r.stdout,'p');assert.equal(r.stderr,'w3 at case.pl line 1.\n');}
 }
 assert.equal(r.exitCode,35);assert.equal(r.stdout,'p');assert.equal(r.stderr,'w3 at case.pl line 1.\nd at case.pl line 1.\n');
 assert.equal(r.trace.at(-1).id,die.id);assert.ok(!r.trace.some(t=>t.id===die.next));assert.deepEqual(r.valueStack,[]);assert.equal(r.temporaries.length,0);
 const ticks=r.tstates;s.start();s.advance();assert.equal(s.snapshot().tstates,ticks);
 const restarted=new ExecutionSession(metadata,image.binary,source);restarted.start();assert.equal(finish(restarted).stderr,r.stderr);
 observations.push({source,steps,trace:r.trace,ops:r.ops});
});
test('die preserves active scope for inspection and emits no following leave or write',()=>{
 const source="my $n=1;while($n){my $x=9;die 'stop';$n--;}print 'never';";
 const s=new ExecutionSession(metadata,image.binary,source);s.start();const r=finish(s);
 assert.equal(r.status,'abnormal');assert.equal(r.exitCode,abi.E_DIE);assert.equal(r.scopeBytes,2);
 assert.equal(r.pads.find(p=>p.name==='$n').value.integer,1);assert.equal(r.pads.find(p=>p.name==='$x').value.integer,9);
 assert.ok(!r.trace.some(t=>r.ops[t.id-1].kind===abi.OP_LEAVE));assert.equal(r.stdout,'');
 observations.push({source,scopeBytes:r.scopeBytes,pads:r.pads,trace:r.trace});
});
test('host stop and timeout remain separate from a language die',()=>{
 const source='while(1){}';
 const stopped=new ExecutionSession(metadata,image.binary,source);stopped.start('compile');finish(stopped);stopped.stop();
 assert.equal(stopped.status,'stopped');assert.equal(stopped.snapshot().exitCode,null);assert.equal(stopped.snapshot().stderr,'');
 const timeout=new ExecutionSession(metadata,image.binary,source,{maxTstates:900000});timeout.start();const r=finish(timeout);
 assert.equal(r.status,'timeout');assert.equal(r.exitCode,null);assert.equal(r.stderr,'');
});
after(()=>save('session'));

test('foreach literal bindings remain observable at fatal stops',()=>{
 for(const source of ['for (1) { $_++; }','for my $x ("literal") { $x=2; }']){
  const s=new ExecutionSession(metadata,image.binary,source);s.start();const r=finish(s);
  assert.equal(r.exitCode,50);assert.equal(r.loops.depth,1);assert.equal(r.loops.highWaterBytes,32);
  const binding=[...r.pads,...r.globals].find(p=>p.bindingId===r.loops.frames[0].bindingId);
  assert.deepEqual(binding.value,r.svs.find(v=>v.id===binding.value.id));
  assert.ok([1,2].includes(binding.value.tag));assert.ok(Array.isArray(binding.value.bytes));
  observations.push({source,loops:r.loops,binding,status:r.status});
 }
});

for(const maxTstates of [20_000_000,150_000_000])test('configurable session budget for reverse sort '+maxTstates,()=>{
 const source='my @a;my $n=64;while($n){push @a,$n;$n--;}print sort {$a<=>$b} @a;';
 const s=new ExecutionSession(metadata,image.binary,source,{maxTstates});s.start();const o=finish(s);
 assert.equal(o.maxTstates,maxTstates);assert.equal(o.status,maxTstates===20_000_000?'timeout':'normal');
 if(o.status==='normal')assert.equal(o.stdout,Array.from({length:64},(_,i)=>i+1).join(''));
 else assert.equal(o.exitCode,null);
 observations.push({name:'configured-budget',maxTstates,status:o.status,tstates:o.tstates,phases:o.phases,pool:o.pool,heap:o.heap,traceCount:o.traceCount,traceTruncated:o.traceTruncated});
});
for(const maxTstates of [0,-1,1.5,NaN,Infinity,Number.MAX_SAFE_INTEGER+1])test('reject invalid session budget '+maxTstates,()=>{
 assert.throws(()=>new ExecutionSession(metadata,image.binary,'print 1;',{maxTstates}),/Invalid T-state budget/);
});
test('pause and stop remain available with a larger execution budget',()=>{
 const s=new ExecutionSession(metadata,image.binary,'while(1){}',{maxTstates:150_000_000});s.start('compile');finish(s);
 s.start();s.advance();s.pause();const paused=s.snapshot();assert.equal(paused.status,'paused');
 s.advance();assert.equal(s.snapshot().tstates,paused.tstates);s.start('op');finish(s);assert.equal(s.status,'paused');s.stop();assert.equal(s.status,'stopped');
});
