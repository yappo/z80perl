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
 ['hook',enable+'$SIG{__WARN__}=sub {print $_[0]};my $x;print $x;','HOOK32_START','VC_NAMESPACE'],
])test('M41 allocation failure '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:220_000_000});a.start();
 a.machine.advance(220_000_000,m=>at(m,label));assert.equal(a.machine.done,false,label);assert.ok(at(a.machine,label),"Did not reach "+label);assert.ok(Number.isInteger(s[space]),space);
 for(let i=0;i<4;i++)a.memory.write(s[space]+4+i,0);
 a.machine.run();assert.equal(a.machine.exitCode,7,JSON.stringify(a.machine.result()));assert.equal(a.machine.fault,null);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});

test('M41 allocation failure numeric-snapshot',async()=>{
 const code=enable+'my $x="bad";print $x+1;';
 const session=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:220_000_000});
 session.start();
 const machine=session.machine;
 function stopAt(label){
  assert.ok(Number.isInteger(s[label]),label);
  machine.advance(220_000_000,m=>at(m,label));
  assert.ok(at(machine,label),'Did not reach '+label);
 }
 stopAt('WARNING42_CACHE');
 stopAt('NC39_ALLOCATE');
 // Fail this cache allocation once. Exception reporting can then allocate normally.
 const nextId=s.BF_NAMESPACE+4;
 const saved=session.memory.peekCpu(nextId,4);
 for(let i=0;i<4;i++)session.memory.write(nextId+i,0);
 stopAt('NC39_OPTIONAL');
 for(let i=0;i<4;i++)session.memory.write(nextId+i,saved[i]);
 machine.run();
 assert.equal(machine.fault,null);
 assert.equal(machine.exitCode,s.MM_E_CAPACITY);
 assert.match(Buffer.from(machine.stderr).toString(),/Z80 memory capacity error/);
 assert.deepEqual(checkBankOwnership(session.memory,s,{machineRoots:true}).problems,[]);
});
