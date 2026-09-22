import test,{after} from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {assembleFile,runSource,inspectResult} from '../../build/m5/tools.mjs';
import {execute,save,image,abi,observations} from './helpers.mjs';
test('allocations and stack high-water marks stay constant across 1 to 1000 iterations',()=>{
 let expected;
 for(const n of [1,10,100,1000]){
  const source=`my $i=0;while($i<${n}){my $x;$x++;if($x==1){my $s='reuse';$saved=$s;}$g++;$i++;}print $i,',',$g,',',$saved;`;
  const {o}=execute('plateau-'+n,source,{stdout:`${n},${n},reuse`,maxTstates:60_000_000});
  const metrics={ops:o.opCount,svs:o.svCount,names:o.names.length,pads:o.pads.length,globals:o.globals.length,constants:o.constantBytes,
    parser:o.parserHighWaterBytes,value:o.valueHighWaterBytes,cpu:o.cpuHighWaterBytes,temp:o.temporaryHighWater,scope:o.scopeHighWaterBytes};
  if(expected)assert.deepEqual(metrics,expected);else expected=metrics;
  assert.equal(o.scopeBytes,0);assert.equal(o.temporaries.length,0);assert.ok(o.pads.filter(p=>p.scope!==0).every(p=>p.value.tag===0));
  observations.push({name:'plateau-metrics-'+n,iterations:n,metrics,tstates:o.tstates,phases:o.phases,traceCount:o.traceCount,traceTruncated:o.traceTruncated});
 }
});
test('infinite and empty loops stop at the host budget without a language exit',()=>{
 for(const source of ['while(1){}','my $n=0;while(1){$n++;}',"while('00'){}"]){
  const r=runSource(source,{image,maxTstates:1_000_000,traceLimit:8}),o=inspectResult(r);
  assert.equal(r.termination,'timeout');assert.equal(r.exitCode,null);assert.equal(r.fault,null);
  assert.equal(r.state.tstates,1_000_000);assert.equal(o.stdout,'');assert.equal(o.stderr,'');
  assert.ok(r.phases.some(p=>p.phase===2));assert.ok(!r.phases.some(p=>p.phase===3));
  assert.ok(o.traceTruncated);assert.equal(o.trace.length,8);assert.ok(o.scopeHighWaterBytes<=2);
  observations.push({source,termination:o.termination,exitCode:o.exitCode,tstates:o.tstates,traceCount:o.traceCount,traceTruncated:o.traceTruncated,scopeHighWaterBytes:o.scopeHighWaterBytes});
 }
});
test('M4 and earlier executable bytes are unchanged',()=>{
 for(const stage of ['m2','m3','m4'])assert.deepEqual(Buffer.from(assembleFile(`runtime/${stage}.asm`).binary),fs.readFileSync(`docs/development/results/${stage}/interpreter.bin`));
 const m1=assembleFile('runtime/m1.asm'),end=m1.symbols.find(s=>s.name.toUpperCase()==='RUNTIME_END').value;
 assert.deepEqual(Buffer.from(m1.binary.slice(0x100,end)),fs.readFileSync('docs/development/results/m1/hello.bin').subarray(0x100,end));
});
test('while OP capacity rejects incomplete programs before running',()=>{
 const source='while(0){}'.repeat(102)+"print '';";
 const {o}=execute('while-op512',source);assert.equal(o.opCount,512);
 execute('while-op-overflow',source+'$n++;',{code:26,message:'Z80 OP capacity error',compileError:true});
});
test('parser overflow in nested while is detected without touching the value arena',()=>{
 const nested=n=>'while(0){'.repeat(n)+'print 1'+'}'.repeat(n);
 const {o}=execute('while-nest17',nested(17));assert.equal(o.parserHighWaterBytes,1968);
 const {r}=execute('while-nest18',nested(18),{code:27,message:'Z80 parser stack capacity error',compileError:true});
 assert.equal(r.memory[abi.VALUE_BASE],0xa5);
});
after(()=>save('capacity'));
