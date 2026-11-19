import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from '../bank-b6/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
test('M59 saved Unicode eval keeps source character interpretation',async()=>{
 const code=String.raw`my$x='"'.chr(0x100).'"';my$y=eval$x;print length($y),":",ord($y),":",$@;`;
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:180000000});
 const label='UNICODE51_LITERAL_SOURCE',address=s[label],page=image.kernel.symbolPages[label]+(address>>>12)-2;
 const at=m=>{const q=m.cpu.getState();return !q.queueDepth&&q.registers.pc===address&&m.memory.locate(address).page===page&&m.memory.read(s.CC59_SOURCE_UTF8)!==0;};
 a.machine.advanceObserved(150000000,at);assert(at(a.machine));a.pause();
 const b=await ExecutionSession.restore(metadata,imageText,await a.save()),r=run(a),q=run(b);
 assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,'1:256:');assert.equal(r.stderr,'');
 assert.equal(q.exitCode,r.exitCode);assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);assert.equal(q.tstates,r.tstates);assert.deepEqual(a.memory.snapshot(),b.memory.snapshot());
 assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
