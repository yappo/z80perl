import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from './fixture.mjs';
import {checkBankOwnership,readU32} from '../../tools/shared/bank-inspect.mjs';
function at(m,label){const c=m.cpu.getState();return !c.queueDepth&&c.registers.pc===s[label]&&m.memory.locate(s[label]).page===image.kernel.symbolPages[label]+((s[label]>>>12)-2);}
const code='my $s="12.5";print $s+1,":",$s+2,":",$s;';
test('M39 numeric cache survives a snapshot before a cache hit',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:150_000_000});a.start();
 a.machine.advance(150_000_000,m=>m.phase===3&&at(m,'NC39_LOOKUP')&&readU32(m.memory.peekCpu(s.S32_CACHE+20,4))!==0);assert.equal(a.machine.done,false);a.pause();
 const b=await ExecutionSession.restore(metadata,imageText,await a.save());const first=run(a),second=run(b);
 assert.equal(first.status,'normal');assert.equal(first.stdout,'13.5:14.5:12.5');assert.equal(second.tstates,first.tstates);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
test('M39 optional numeric cache allocation failure preserves a successful conversion',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:150_000_000});a.start();
 a.machine.advance(150_000_000,m=>m.phase===3&&at(m,'NC39_ALLOCATE'));assert.equal(a.machine.done,false);
 const saved=a.memory.peekCpu(s.BF_NAMESPACE+4,4);for(let i=0;i<4;i++)a.memory.write(s.BF_NAMESPACE+4+i,0);
 a.machine.advance(150_000_000,m=>at(m,'NC39_OPTIONAL'));assert.equal(a.machine.done,false);for(let i=0;i<4;i++)a.memory.write(s.BF_NAMESPACE+4+i,saved[i]);
 a.machine.run();const r=a.machine.result();assert.equal(r.exitCode,0);assert.equal(Buffer.from(r.stdout).toString(),'13.5:14.5:12.5');assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
