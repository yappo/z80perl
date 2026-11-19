import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from '../bank-b6/fixture.mjs';
import {fixture,add,pause,owners,release} from '../bank-b5/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const code='$SIG{__WARN__}=sub{print $_[0]};print sleep(-1),":",0+$!;';
test('M59 negative sleep hook full release',()=>{
 const f=fixture([code],add+'\nlive: NOP',{pages:256,maxTstates:180000000});
 pause(f);owners(f);release(f);
});
test('M59 negative sleep resumes after saved warning hook',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:180000000});
 const label='SLEEP59_NEGATIVE_RESUME',address=s[label];
 const at=m=>{const q=m.cpu.getState();return !q.queueDepth&&q.registers.pc===address&&m.memory.locate(address).page===image.kernel.symbolPages[label]+(address>>>12)-2;};
 a.machine.advanceObserved(180000000,at);assert(at(a.machine));a.pause();
 const b=await ExecutionSession.restore(metadata,imageText,await a.save());
 const r=run(a),q=run(b);assert.equal(r.exitCode,0,r.stderr);assert.match(r.stdout,/negative argument/);
 assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);assert.equal(q.tstates,r.tstates);
 assert.deepEqual(a.memory.snapshot(),b.memory.snapshot());
 assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
