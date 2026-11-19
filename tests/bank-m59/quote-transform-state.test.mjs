import test from 'node:test';import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from '../bank-b6/fixture.mjs';
import {fixture,add,pause,owners,release} from '../bank-b5/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const program=String.raw`my%h=(a=>"c.d");my$x="\Q$h{qq(a)}\E";print $x,":",ucfirst("hello WORLD");`;
test('M59 transformed quotes release all owners',()=>{
 const f=fixture([program],add+'\nlive: NOP',{pages:256,maxTstates:200000000});pause(f);owners(f);release(f);
});
for(const[name,label,code,extra]of[
 ['quote-element-parse','QUOTE42_RESTORE',program,m=>m.memory.read(s.QI42_COUNT)!==0],
 ['quotemeta-output','UPPER59_WRITE_BYTE',String.raw`my$x="\Q[a.b]\E";print $x;`,m=>m.memory.read(s.X32_OP)===172&&m.memory.read(s.U51_OUT)>0],
])test('M59 saved '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000}),address=s[label],page=image.kernel.symbolPages[label]+(address>>>12)-2;
 const at=m=>{const c=m.cpu.getState();return !c.queueDepth&&c.registers.pc===address&&m.memory.locate(address).page===page&&extra(m);};
 a.machine.advanceObserved(150000000,at);assert(at(a.machine));a.pause();
 const b=await ExecutionSession.restore(metadata,imageText,await a.save()),r=run(a),q=run(b),p=reference('m59-saved-'+name,code);
 assert.equal(r.exitCode,p.status,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);assert.equal(q.tstates,r.tstates);assert.deepEqual(a.memory.snapshot(),b.memory.snapshot());assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
