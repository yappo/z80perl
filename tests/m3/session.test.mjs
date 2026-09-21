import test,{after} from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession} from '../../build/m3/session.mjs';
import {runSource,inspectResult} from '../../build/m3/tools.mjs';
import {image,abi,save,observations} from './helpers.mjs';
const metadata={stage:'M3',symbols:abi,origin:image.origin,entry:image.entry,perl:'5.44.0',binarySha256:'test-image'};
function finish(s){while(s.status==='running')s.advance();return s.snapshot();}
test('M3 portable session and CLI observe identical results including pad and globals',()=>{
 for(const source of ['my $n=2; $n=$n+$n; print $n;', 'print $x; $x++; print $x;', 'print 1/0;',"my $n='x'; $n++;",'my $n=$n+1; print $n;']){
  const s=new ExecutionSession(metadata,image.binary,source,{sliceTstates:17});s.start();const r=finish(s),cli=inspectResult(runSource(source,{image}));
  for(const key of ['stdout','stderr','tstates','ops','svs','pads','globals','temporaries','trace','tokens'])assert.deepEqual(r[key],cli[key],key);
  observations.push({kind:'portable session under Node, not browser UI',source,status:r.status,stdout:r.stdout,stderr:r.stderr,tstates:r.tstates});
 }
});
test('OP pause shows ADD temporary before SASSIGN, then independent stored IV and reclaimed arena',()=>{
 const s=new ExecutionSession(metadata,image.binary,'my $n=2; $n=$n+$n; print $n;');
 s.start('compile');let r=finish(s);assert.equal(r.stdout,'');assert.equal(r.traceCount,0);assert.equal(r.pads[0].value.tag,0);
 for(let i=1;i<=6;i++){s.start('op');r=finish(s);assert.equal(r.currentOp,i);}
 assert.equal(r.pads[0].value.integer,2);assert.equal(r.temporaries[0].integer,4);assert.deepEqual(r.valueStack,[513]);
 s.start('op');r=finish(s);assert.equal(r.currentOp,7);assert.equal(r.pads[0].value.integer,4);assert.equal(r.temporaries.length,0);assert.deepEqual(r.valueStack,[]);
 s.start();r=finish(s);assert.equal(r.stdout,'4');assert.equal(r.status,'normal');
});
test('M3 user stop and finite instruction budget stay distinct from runtime errors',()=>{
 const source='my $n=2; print $n*$n;';
 const s=new ExecutionSession(metadata,image.binary,source,{sliceTstates:100});s.start();s.advance();s.pause();const ticks=s.snapshot().tstates;s.advance();assert.equal(s.snapshot().tstates,ticks);
 s.stop();assert.equal(s.status,'stopped');assert.equal(s.snapshot().exitCode,null);
 const limited=new ExecutionSession(metadata,image.binary,source,{maxTstates:12345});limited.start();const r=finish(limited);assert.equal(r.status,'timeout');assert.equal(r.tstates,12345);assert.equal(r.exitCode,null);
});
after(()=>save('session'));
