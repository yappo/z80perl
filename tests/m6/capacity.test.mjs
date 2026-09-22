import test,{after} from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {assembleFile,runSource,runMachine} from '../../build/m6/tools.mjs';
import {m6Options} from '../../tools/shared/m6-input.mjs';
import {execute,save,image,abi,observations} from './helpers.mjs';
test('warning loops reuse values and leave stacks empty',()=>{
 let expected;
 for(const n of [1,10,100,1000]){
  const source=`my $i=0;while($i<${n}){my $x;warn $x,1+2,"\\n";$i++;}print $i;`;
  const {o}=execute('warning-plateau-'+n,source,{stdout:String(n),stderr:'3\n'.repeat(n),maxTstates:60_000_000});
  const metrics={ops:o.opCount,svs:o.svCount,pads:o.pads.length,globals:o.globals.length,constants:o.constantBytes,
    parser:o.parserHighWaterBytes,value:o.valueHighWaterBytes,cpu:o.cpuHighWaterBytes,temp:o.temporaryHighWater,scope:o.scopeHighWaterBytes};
  if(expected)assert.deepEqual(metrics,expected);else expected=metrics;
  assert.equal(o.scopeBytes,0);assert.equal(o.temporaries.length,0);
  observations.push({iterations:n,metrics,tstates:o.tstates,phases:o.phases,traceCount:o.traceCount});
 }
});
test('M1 to M5 executable bytes remain reproducible',()=>{
 for(const stage of ['m2','m3','m4','m5'])assert.deepEqual(Buffer.from(assembleFile(`runtime/${stage}.asm`).binary),fs.readFileSync(`docs/development/results/${stage}/interpreter.bin`));
 const m1=assembleFile('runtime/m1.asm'),end=m1.symbols.find(s=>s.name.toUpperCase()==='RUNTIME_END').value;
 assert.deepEqual(Buffer.from(m1.binary.slice(0x100,end)),fs.readFileSync('docs/development/results/m1/hello.bin').subarray(0x100,end));
});
test('maximum argument count allowed by the OP budget and its boundary',()=>{
 const source="my $s='';warn "+Array(255).fill("$s").join(',')+";warn "+Array(253).fill("$s").join(',')+';';
 const {o}=execute('512-op-warning',source,{stderr:"Warning: something's wrong at case.pl line 1.\n".repeat(2)});
 assert.equal(o.opCount,512);assert.equal(o.valueHighWaterBytes,510);
 execute('op-capacity',source+'$n++;',{code:26,message:'Z80 OP capacity error',compileError:true});
});
test('joined output can exceed the constant arena without allocating another string',()=>{
 const value='x'.repeat(1000),source=`my $s='${value}';warn $s,$s,$s,$s,$s,"\\n";`;
 const {o}=execute('large-joined-message',source,{stderr:value.repeat(5)+'\n'});
 assert.equal(o.constantBytes,1001);assert.equal(o.temporaryHighWater,0);
});
test('malformed diagnostic operands are rejected by the CPU before output',()=>{
 for(const [count,code] of [[0,10],[1025,10],[2,1]]){
  const source="warn 'x';",r=runSource(source,{image});
  // Restart BOOT with a valid Z80-compiled image and a deliberately bad operand.
  const memory=r.memory.slice(),id=r.trace.find(t=>memory[abi.OP_BASE+(t.id-1)*16]===abi.OP_WARN).id;
  const a=abi.OP_BASE+(id-1)*16+10;memory[a]=count&255;memory[a+1]=count>>8;
  const bad=runMachine({...image,entry:abi.BOOT},{...m6Options(Buffer.from(source),abi),prepareMemory(m){m.set(memory);}});
  assert.equal(bad.fault,null);assert.equal(bad.exitCode,code);
  assert.equal(bad.stdout.toString(),'');assert.equal(bad.stderr.toString(),'Z80 runtime error at case.pl line 1.\n');
  observations.push({kind:'corrupt operand',count,exitCode:bad.exitCode,stderr:bad.stderr.toString()});
 }
});
after(()=>save('capacity'));
