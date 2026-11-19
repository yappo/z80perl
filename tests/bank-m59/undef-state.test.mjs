import test from 'node:test';import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from '../bank-b6/fixture.mjs';
import {fixture,add,pause,owners,release} from '../bank-b5/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const code='sub f($){$_[0]}my$r=\\&f;undef &f;print defined(&$r)?1:0;*f=sub{8};print $r->();';
test('M59 undef CODE full release',()=>{const f=fixture([code],add+'\nlive: NOP',{pages:256,maxTstates:180000000});pause(f);owners(f);release(f);});
test('M59 undef CODE snapshot before replacing body',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:180000000});
 const label='UNDEF59_RUN',ad=s[label],at=m=>{const q=m.cpu.getState();return !q.queueDepth&&q.registers.pc===ad&&m.memory.locate(ad).page===image.kernel.symbolPages[label]+(ad>>>12)-2;};
 a.machine.advance(20000000);a.machine.advanceObserved(90000000,at);assert(at(a.machine));a.pause();const b=await ExecutionSession.restore(metadata,imageText,await a.save());
 const r=run(a),q=run(b);assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,'08');assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);assert.equal(q.tstates,r.tstates);assert.deepEqual(a.memory.snapshot(),b.memory.snapshot());assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
