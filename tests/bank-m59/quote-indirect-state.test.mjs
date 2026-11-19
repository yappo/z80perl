import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';

test('M59 bare interpolation restores while its quoted state is suspended',async()=>{
 const code=String.raw`my $x=7;my $r=\$x;print "$$r/@{[qq($$r)]}";`;
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:180000000});
 const label='QUOTE59_NAME_END',address=s[label],page=image.kernel.symbolPages[label]+(address>>>12)-2;
 const at=m=>{const q=m.cpu.getState();return !q.queueDepth&&q.registers.pc===address&&m.memory.locate(address).page===page;};
 a.machine.advanceObserved(120000000,at);assert(at(a.machine));a.pause();
 assert.equal(a.memory.read(s.CC32_LEX_QUOTE),0);
 assert.equal(a.memory.read(s.QI42_COUNT),1);
 assert.equal(a.memory.read(s.QI42_DEPTH),0);
 const b=await ExecutionSession.restore(metadata,imageText,await a.save()),r=run(a),q=run(b),p=reference('m59-indirect-save',code);
 assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.equal(q.tstates,r.tstates);assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);
 assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());
 assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
