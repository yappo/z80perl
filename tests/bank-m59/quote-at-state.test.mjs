import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from '../bank-b6/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
test('M59 saved quote lookahead restores source position',async()=>{
 const code='BEGIN{$^H|=8388608;}my@あ=(3,4);print "@ @あ:@!";';
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000});
 const label='QUOTE59_ARRAY_RESTORE',address=s[label],page=image.kernel.symbolPages[label]+(address>>>12)-2;
 const at=m=>{const q=m.cpu.getState();return !q.queueDepth&&q.registers.pc===address&&m.memory.locate(address).page===page;};
 a.machine.advanceObserved(160000000,at);assert(at(a.machine));a.pause();
 const b=await ExecutionSession.restore(metadata,imageText,await a.save()),r=run(a),q=run(b);
 assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,'@ 3 4:@!');assert.equal(r.stderr,'');
 assert.equal(q.exitCode,r.exitCode);assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);assert.equal(q.tstates,r.tstates);assert.deepEqual(a.memory.snapshot(),b.memory.snapshot());
 assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
