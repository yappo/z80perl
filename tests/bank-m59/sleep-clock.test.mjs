import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from '../bank-b6/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';

test('M59 sleep snapshot keeps duration and uses the restored real clock',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source('print sleep 2;')],{maxTstates:120000000});
 a.machine.clock.now=()=>1000;
 const address=s.SLEEP59_POLL;
 const at=m=>{const q=m.cpu.getState();return !q.queueDepth&&q.registers.pc===address&&m.memory.locate(address).page===image.kernel.symbolPages.SLEEP59_POLL+(address>>>12)-2;};
 a.machine.advanceObserved(120000000,at);assert(at(a.machine));a.pause();
 const b=await ExecutionSession.restore(metadata,imageText,await a.save());
 // Returning after a later real-world time must not restart the wait.
 a.machine.clock.now=()=>4000;b.machine.clock.now=()=>4000;
 const r=run(a),q=run(b);assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,'3');
 assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);assert.equal(q.tstates,r.tstates);
 assert.deepEqual(a.memory.snapshot(),b.memory.snapshot());
 assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
