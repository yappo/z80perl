import test,{after} from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession} from '../../build/m11/session.mjs';
import {runSource,inspectResult} from '../../build/m11/tools.mjs';
import {image,abi,save,observations} from './helpers.mjs';
const metadata={stage:'M11',symbols:abi,origin:image.origin,entry:image.entry,perl:'5.44.0',binarySha256:'test-image'};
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
 assert.deepEqual(r.ops.map(o=>[o.kind,o.next,o.child,o.sibling,o.operand]),[
  [1,2,0,4,1],[1,3,0,3,2],[1,4,0,0,3],[7,5,2,0,0],
  [25,6,1,8,2],[1,7,0,0,4],[2,8,6,0,1],[29,9,7,10,0],[1,10,0,0,5],
  [26,11,9,13,1],[1,12,0,0,6],[2,13,11,0,1],[29,0,12,0,0],
 ]);
 const steps=[];
 for(let i=0;i<20;i++){
  s.start('op');r=finish(s);steps.push({op:r.currentOp,status:r.status,stdout:r.stdout,stderr:r.stderr,valueStack:r.valueStack,temporaries:r.temporaries.length});
  if(r.status==='abnormal')break;
  if(r.currentOp===5){assert.equal(r.stderr,'');assert.equal(r.valueStack.length,2);assert.equal(r.temporaries.length,1);}
  if(r.currentOp===6){assert.equal(r.stderr,'w3 at case.pl line 1.\n');assert.equal(r.stdout,'');assert.deepEqual(r.valueStack,[]);assert.equal(r.temporaries.length,0);}
  if(r.currentOp===10){assert.equal(r.stdout,'p');assert.equal(r.stderr,'w3 at case.pl line 1.\n');}
 }
 assert.equal(r.exitCode,35);assert.equal(r.stdout,'p');assert.equal(r.stderr,'w3 at case.pl line 1.\nd at case.pl line 1.\n');
 assert.deepEqual(r.trace.map(t=>t.id),[1,2,3,4,5,6,7,8,9,10]);assert.deepEqual(r.valueStack,[]);assert.equal(r.temporaries.length,0);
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
