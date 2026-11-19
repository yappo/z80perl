import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession, imageText, image, metadata, s, source, run} from '../bank-b6/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';

const code='my $h={}; my @out=grep {1} 4,@{$h->{a}}; print join(",",@out),":",ref($h->{a});';
async function atAllocation() {
  const session=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:160000000});
  const label='RUN59_NEW_REFERENT', address=s[label];
  assert.ok(Number.isInteger(address),label);
  function at(machine) {
    const state=machine.cpu.getState();
    return !state.queueDepth && state.registers.pc===address &&
      machine.memory.locate(address).page===image.kernel.symbolPages[label]+(address>>>12)-2;
  }
  session.machine.advanceObserved(150000000,at);
  assert.ok(at(session.machine),'reached allocation for the actual hash element');
  return session;
}

test('M59 restores during autovivification of an operand in a grep list',async()=>{
  const a=await atAllocation();
  a.pause();
  const b=await ExecutionSession.restore(metadata,imageText,await a.save());
  const original=run(a), restored=run(b);
  assert.equal(original.stdout,'4:ARRAY');
  assert.equal(original.exitCode,0,original.stderr);
  assert.equal(restored.exitCode,0,restored.stderr);
  assert.equal(restored.stdout,original.stdout);
  assert.equal(restored.stderr,original.stderr);
  assert.equal(restored.tstates,original.tstates);
  assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());
  assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});

test('M59 releases the new array if its RV cannot be allocated',async()=>{
  const a=await atAllocation();
  for(let i=0;i<4;i++)a.memory.write(s.V32_NAMESPACE+4+i,0);
  const result=run(a);
  assert.equal(result.exitCode,7,result.stderr);
  assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
