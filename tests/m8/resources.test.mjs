import test,{after} from 'node:test';
import assert from 'node:assert/strict';
import {execute,save,abi,observations} from './helpers.mjs';
import {ExecutionSession} from '../../build/m8/session.mjs';
import {image} from './helpers.mjs';
const metadata={stage:'M8',symbols:abi,origin:image.origin,entry:image.entry,perl:'5.44.0',binarySha256:'test-image'};
function finish(s){while(s.status==='running')s.advance();return s.snapshot();}
test('complex conditions and statements reuse temporaries across 1 to 1000 iterations',()=>{
 let baseline;
 for(const n of [1,10,100,1000]){
  const source=`my $i=0;my $limit=${n};my $a=2;my $b=3;while($i+1<=$limit+0){my $t=($a+$b)*($b-$a);if($t+$a>$b*2){$saved=$t+$a;}else{die 'bad';}$i++;}print $i,",",$saved;`;
  const {o}=execute('plateau-'+n,source,{stdout:n+',7',maxTstates:150_000_000,traceLimit:0});
  const metrics={opCount:o.opCount,svCount:o.svCount,names:o.names.length,pads:o.pads.length,globals:o.globals.length,constantBytes:o.constantBytes,
   value:o.valueHighWaterBytes,temp:o.temporaryHighWater,scope:o.scopeHighWaterBytes,cpu:o.cpuHighWaterBytes,parser:o.parserHighWaterBytes};
  if(baseline)assert.deepEqual(metrics,baseline);else baseline=metrics;
  assert.equal(o.temporaries.length,0);assert.equal(o.scopeBytes,0);
  assert.equal(o.pads.find(p=>p.name==='$t').value.tag,0);
  observations.push({name:'plateau-measurement',iterations:n,metrics,tstates:o.tstates,phases:o.phases});
 }
});
test('each statement and branch consumes its values before the following OP',()=>{
 const source='my $a=2;my $b=3;my $i=0;while($i+1<=2){my $n=($a+$b)*($b-$a);if($n>$a+$b-1){print $n+$a,",";}else{die "bad";}$i++;}warn $a+$b,"\\n";';
 const s=new ExecutionSession(metadata,image.binary,source);s.start('compile');let current=finish(s),previous=null;
 const boundaries=new Set([abi.OP_DECLARE,abi.OP_SASSIGN,abi.OP_PRINT,abi.OP_WARN,abi.OP_INC,abi.OP_DEC,abi.OP_COND_EXPR,abi.OP_ENTER,abi.OP_LEAVE,abi.OP_NULL]);
 const samples=[];
 while(!s.machine.done){
  s.start('op');current=finish(s);
  if(previous&&boundaries.has(previous.kind)){
   assert.deepEqual(current.valueStack,[],previous.name);assert.equal(current.temporaries.length,0,previous.name);
   samples.push({afterOp:previous.id,next:current.currentOp,valueDepth:current.valueStack.length,temporaries:current.temporaries.length});
  }
  previous=current.ops.find(p=>p.id===current.currentOp);
 }
 assert.equal(current.status,'normal');assert.equal(current.stdout,'7,7,');assert.equal(current.stderr,'5\n');
 observations.push({name:'boundary-steps',source,samples,trace:current.trace,ops:current.ops});
});
test('temporary capacity errors occur without spilling into scope storage',()=>{
 // Eight short unary chains and seven additions isolate the temp limit
 // from the parser stack, constant SV and OP capacity limits.
 for(const count of [256,257]){
  const terms=Array.from({length:8},(_,i)=>'- '.repeat(31+(i===0?count-255:0))+'$a');
  const source='my $a=1;if('+terms.join(' + ')+'){print 1;}';
  const {o}=execute('temporary-limit-'+count,source,count===256?{stdout:'1'}:{code:abi.E_TEMP,message:'Z80 temporary capacity error'});
  assert.equal(o.temporaryHighWater,256);
 }
});
after(()=>save('resources'));
