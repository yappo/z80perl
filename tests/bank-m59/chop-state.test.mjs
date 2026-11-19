import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from '../bank-b6/fixture.mjs';
import {fixture,add,pause,owners,release} from '../bank-b5/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const code='my@a=("oneX","twoY");print chop(@a),":",join(",",@a);';
test('M59 chop releases result and temporary owners',()=>{
 const f=fixture([code],add+'\nlive: NOP',{pages:256,maxTstates:200000000});pause(f);owners(f);release(f);
});
test('M59 chop saves between taking the tail and assigning the prefix',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000}),label='CHOP59_ASSIGN_PREFIX',address=s[label],page=image.kernel.symbolPages[label]+(address>>>12)-2;
 const at=m=>{const q=m.cpu.getState();return !q.queueDepth&&q.registers.pc===address&&m.memory.locate(address).page===page;};
 a.machine.advanceObserved(150000000,at);assert(at(a.machine));a.pause();
 const b=await ExecutionSession.restore(metadata,imageText,await a.save()),r=run(a),q=run(b);
 assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,'Y:one,two');assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);assert.equal(q.tstates,r.tstates);
 assert.deepEqual(a.memory.snapshot(),b.memory.snapshot());assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
