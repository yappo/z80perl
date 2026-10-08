import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {readU32,checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';

test('current ABI saves and resumes partway through a placeholder RHS copy',async()=>{
 const input=`(undef,my @p)=(0,${Array.from({length:40},(_,i)=>i+1).join(',')},);print scalar @p,":",$p[0],":",$p[39];`;
 const a=await ExecutionSession.create(metadata,imageText,[source(input)]);
 a.start('run');a.machine.advance(100_000_000,m=>m.phase===3&&m.memory.peekCpu(s.X32_OP,1)[0]===58&&readU32(m.memory.peekCpu(s.X32_LIST_CURSOR,4))>0);
 assert.equal(a.machine.done,false);assert.equal(a.machine.memory.peekCpu(s.X32_OP,1)[0],58);
 a.pause();run(a,'boundary');assert.equal(a.observe().snapshot.available,true);
 const saved=await a.save(),b=await ExecutionSession.restore(metadata,imageText,saved);
 const first=run(a),second=run(b);
 assert.equal(first.status,'normal');assert.equal(second.stdout,'40:1:40');
 assert.equal(second.stdout,first.stdout);assert.equal(second.tstates,first.tstates);
 assert.deepEqual(b.machine.memory.snapshot(),a.machine.memory.snapshot());
 assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
