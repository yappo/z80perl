import test,{after} from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession} from '../../build/m5/session.mjs';
import {runSource,inspectResult} from '../../build/m5/tools.mjs';
import {image,abi,save,observations} from './helpers.mjs';
const metadata={stage:'M5',symbols:abi,origin:image.origin,entry:image.entry,perl:'5.44.0',binarySha256:'test-image'};
function finish(s){while(s.status==='running')s.advance();return s.snapshot();}
test('portable M5 session matches CLI for loops, nesting and runtime errors',()=>{
 for(const source of ['my $n=0;while($n<3){print $n;$n++;}', 'my $n=2;while($n){my $x;if($n==1){$x++;print $x;}$n--;}', "my $n=0;while($n<1){$n='x';}"]){
  const s=new ExecutionSession(metadata,image.binary,source,{sliceTstates:31});s.start();const r=finish(s),cli=inspectResult(runSource(source,{image}));
  for(const k of ['stdout','stderr','ops','trace','pads','globals','tstates','scopeBytes','scopeHighWaterBytes','temporaries'])assert.deepEqual(r[k],cli[k],k);
  observations.push({kind:'portable session under Node',source,status:r.status,stdout:r.stdout,stderr:r.stderr,tstates:r.tstates,trace:r.trace.map(t=>t.id)});
 }
});
test('stepping observes fresh undef, per-iteration scope release and reused OP ids',()=>{
 const source='my $i=0;while($i<2){my $x;$x++;print $x;$i++;}';
 const s=new ExecutionSession(metadata,image.binary,source);s.start('compile');let r=finish(s);
 assert.equal(r.traceCount,0);assert.equal(r.stdout,'');
 const x=r.pads.find(p=>p.name==='$x'),decl=r.ops.find(p=>p.kind===abi.OP_DECLARE&&p.operand===x.value.id);
 const inc=r.ops.find(p=>p.kind===abi.OP_INC&&p.operand===x.value.id);
 const condition=r.ops.find(p=>p.kind===abi.OP_LT).child;
 let fresh=0,updated=0,checks=0;const steps=[];
 for(let n=0;n<80;n++){
  s.start('op');r=finish(s);if(r.status==='normal')break;
  assert.equal(r.status,'paused');const op=r.ops[r.currentOp-1],value=r.pads.find(p=>p.name==='$x').value;
  if(op.id===decl.id||op.id===inc.id){assert.equal(value.tag,0);assert.equal(r.scopeBytes,2);if(op.id===inc.id)fresh++;}
  if(op.kind===abi.OP_PRINT){assert.equal(value.tag,1);assert.equal(value.integer,1);updated++;}
  if(op.id===condition){assert.equal(value.tag,0);assert.equal(r.scopeBytes,0);assert.equal(r.temporaries.length,0);assert.deepEqual(r.valueStack,[]);checks++;}
  steps.push({op:op.id,xTag:value.tag,x:value.integer,scope:r.scopeBytes,temp:r.temporaries.length,stdout:r.stdout});
 }
 assert.equal(r.status,'normal');assert.equal(r.stdout,'11');assert.equal(fresh,2);assert.equal(updated,2);assert.equal(checks,3);
 observations.push({source,kind:'per-OP lifetime observations',steps});
});
test('pause resumes an infinite loop, stop and timeout remain distinct from die',()=>{
 const source='while(1){}',s=new ExecutionSession(metadata,image.binary,source,{sliceTstates:1000});
 s.start('compile');finish(s);s.start('op');finish(s);s.start();s.advance();s.pause();const ticks=s.snapshot().tstates;
 s.advance();assert.equal(s.snapshot().tstates,ticks);s.start();s.advance();assert.ok(s.snapshot().tstates>ticks);
 s.stop();assert.equal(s.status,'stopped');assert.equal(s.snapshot().exitCode,null);assert.equal(s.snapshot().stderr,'');
 const stoppedTicks=s.snapshot().tstates;s.start();s.advance();assert.equal(s.snapshot().tstates,stoppedTicks);
 const limit=new ExecutionSession(metadata,image.binary,source,{maxTstates:900000});limit.start();const r=finish(limit);
 assert.equal(r.status,'timeout');assert.equal(r.tstates,900000);assert.equal(r.exitCode,null);assert.equal(r.stderr,'');
 observations.push({source,userStop:s.snapshot().status,hostLimit:r.status,exitCode:r.exitCode,tstates:r.tstates});
});
after(()=>save('session'));
