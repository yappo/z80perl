import test from 'node:test';import assert from 'node:assert/strict';
import{ExecutionSession,imageText,metadata,source,run,s,image}from'../bank-b6/fixture.mjs';
import{fixture,add,pause,owners,release}from'../bank-b5/fixture.mjs';
import{checkBankOwnership}from'../../tools/shared/bank-inspect.mjs';
const code='END{print "E:$?";$?=7}{local $?=9;exit 3}';
for(const [name,code]of[
 ['locals', 'END{$?=7}{local $?=9;exit 3}'],
 ['compile','END{$?=7}BEGIN{exit 3}'],
])test('M59 exit full release '+name,()=>{
 const f=fixture([code],`CALL machine32_enter
JP C,failed
CALL machine32_source
CP MM_E_EXIT
JP NZ,failed
CALL machine32_restore
JP C,failed
LD A,MM_E_EXIT
CALL destroy35_finish
CP 7
JP NZ,failed
live: NOP`,{pages:256,maxTstates:180000000});pause(f);owners(f);release(f);
});
for(const label of ['EXIT59_REQUEST','PHASE32_FINISH_NEXT'])test('M59 saved exit at '+label,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:180000000}),address=s[label],page=image.kernel.symbolPages[label]+(address>>>12)-2;
 const at=m=>{const c=m.cpu.getState();return !c.queueDepth&&c.registers.pc===address&&m.memory.locate(address).page===page;};
 a.machine.advanceObserved(180000000,at);assert(at(a.machine));a.pause();const b=await ExecutionSession.restore(metadata,imageText,await a.save());
 const r=run(a),q=run(b);assert.equal(r.exitCode,7,r.stderr);assert.equal(r.stdout,'E:0');assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);assert.equal(q.exitCode,r.exitCode);assert.equal(q.tstates,r.tstates);assert.deepEqual(a.memory.snapshot(),b.memory.snapshot());assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});

test('M59 global destructor exit leaves releasable roots',()=>{
 const f=fixture(['$|=1;END{print "E"}package A;sub DESTROY{exit 7}package main;our$o=bless{},"A";'],add+`
XOR A
CALL destroy35_finish
CP 7
JP NZ,failed
live: NOP`,{pages:256,maxTstates:180000000});pause(f);owners(f);release(f);
});
