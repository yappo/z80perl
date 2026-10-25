import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,s,image} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
function at(m,label){const c=m.cpu.getState();return !c.queueDepth&&c.registers.pc===s[label]&&m.memory.locate(s[label]).page===image.kernel.symbolPages[label]+((s[label]>>>12)-2);}
const enable='BEGIN {${^WARNING_BITS}=pack("H*","0000000400000000000004");}';
for(const [name,code,label,space]of [
 ['magic','BEGIN {${^WARNING_BITS}="a";}print 1;','WARNING41_NEW','V32_NAMESPACE'],
 ['mask','BEGIN {${^WARNING_BITS}="a";}print 1;','WARNING41_NORMALIZE','V32_NAMESPACE'],
 ['compiler-message','sub f () {1}sub f () {2}print f();','WARNING41_COMPILE_BEGIN','VC_NAMESPACE'],
 ['numeric-snapshot',enable+'my $x="bad";print $x+1;','WARNING41_FREEZE_OPERANDS','V32_NAMESPACE'],
 ['hook',enable+'$SIG{__WARN__}=sub {print $_[0]};my $x;print $x;','HOOK32_START','VC_NAMESPACE'],
])test('M41 allocation failure '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:220_000_000});a.start();
 a.machine.advance(220_000_000,m=>at(m,label));assert.equal(a.machine.done,false,label);assert.ok(at(a.machine,label),"Did not reach "+label);assert.ok(Number.isInteger(s[space]),space);
 for(let i=0;i<4;i++)a.memory.write(s[space]+4+i,0);
 a.machine.run();assert.equal(a.machine.exitCode,7,JSON.stringify(a.machine.result()));assert.equal(a.machine.fault,null);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
