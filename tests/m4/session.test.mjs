import test,{after} from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession} from '../../build/m4/session.mjs';
import {runSource,inspectResult} from '../../build/m4/tools.mjs';
import {image,abi,save,observations} from './helpers.mjs';
const metadata={stage:'M4',symbols:abi,origin:image.origin,entry:image.entry,perl:'5.44.0',binarySha256:'test-image'};
function finish(s){while(s.status==='running')s.advance();return s.snapshot();}
test('portable M4 session observes identical branch edges, values and output to CLI',()=>{
 for(const source of ["if(0){print 'T'}else{print 'F'}",'my $n=-1;if($n<0){my $n=$n-1;print $n;}print $n;',"if(0){print 1/0;}else{print 2}","my $n='x';if($n<1){}"]){
 const s=new ExecutionSession(metadata,image.binary,source,{sliceTstates:31});s.start();const r=finish(s),cli=inspectResult(runSource(source,{image}));
 for(const k of ['stdout','stderr','ops','trace','pads','globals','tstates','scopeBytes','scopeHighWaterBytes'])assert.deepEqual(r[k],cli[k],k);
 observations.push({kind:'portable session under Node',source,stdout:r.stdout,stderr:r.stderr,status:r.status,trace:r.trace.map(t=>t.id),tstates:r.tstates});
 }
});
test('OP stepping follows false edge and shows scope enter and leave',()=>{
 const s=new ExecutionSession(metadata,image.binary,"if(0){print 'T'}else{my $n=2;print $n}");
 s.start('compile');let r=finish(s);assert.equal(r.traceCount,0);assert.equal(r.stdout,'');
 const branch=r.ops.find(p=>p.kind===23);assert.ok(branch.trueNext&&branch.falseNext);
 s.start('op');r=finish(s);assert.equal(r.currentOp,r.entry);
 s.start('op');r=finish(s);assert.equal(r.currentOp,branch.id);assert.deepEqual(r.valueStack,[1]);
 s.start('op');r=finish(s);assert.equal(r.currentOp,branch.falseNext);assert.equal(r.scopeBytes,0);assert.deepEqual(r.valueStack,[]);
 s.start('op');r=finish(s);assert.equal(r.scopeBytes,2);
 s.start();r=finish(s);assert.equal(r.stdout,'2');assert.equal(r.scopeBytes,0);assert.equal(r.pads[0].value.tag,0);assert.ok(!r.trace.some(t=>t.id===branch.trueNext));
});
after(()=>save('session'));
