import test from 'node:test';import assert from 'node:assert/strict';
import{ExecutionSession,imageText,metadata,source,run,s,image}from'../bank-b6/fixture.mjs';
import{fixture,add,pause,owners,release}from'../bank-b5/fixture.mjs';
import{checkBankOwnership}from'../../tools/shared/bank-inspect.mjs';
const code='my$x=chr(304).chr(0x10400);my$y=lc$x;print length($y),":",uc(lc("AbC"));';
test('M59 lowercase and uppercase shared conversion releases all owners',()=>{
 const f=fixture([code],add+'\nlive: NOP',{pages:256,maxTstates:180000000});pause(f);owners(f);release(f);
});
test('M59 lowercase saves in the middle of a multi-character mapping',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:180000000}),label='UPPER59_WRITE_BYTE',address=s[label],page=image.kernel.symbolPages[label]+(address>>>12)-2;
 const at=m=>{const c=m.cpu.getState();return !c.queueDepth&&c.registers.pc===address&&m.memory.locate(address).page===page&&m.memory.read(s.X32_OP)===168&&m.memory.read(s.UC59_INDEX)===1;};
 a.machine.advanceObserved(180000000,at);assert(at(a.machine));a.pause();const b=await ExecutionSession.restore(metadata,imageText,await a.save()),r=run(a),q=run(b);
 assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,'3:ABC');assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);assert.equal(q.tstates,r.tstates);assert.deepEqual(a.memory.snapshot(),b.memory.snapshot());assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
test('M59 lowercase expansion crosses a buffer page',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source('my$x=("A"x4095).chr(304);my$y=lc$x;print length($y),":",ord(substr($y,4095)),":",ord(substr($y,4096));')],{maxTstates:500000000}),r=run(a);
 assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,'4097:105:775');assert.equal(r.stderr,'');assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
