import test from 'node:test';import assert from 'node:assert/strict';
import{ExecutionSession,imageText,metadata,source,run,s}from'../bank-b6/fixture.mjs';
import{checkBankOwnership}from'../../tools/shared/bank-inspect.mjs';
test('M59 clock and reference bootstrap register from their own ROM',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source('Time::HiRes::bootstrap();List::Util::bootstrap();my($s,$u)=Time::HiRes::gettimeofday();print $s,":",$u,":",builtin::reftype([]);')],{maxTstates:150000000});a.machine.clock.now=()=>1730000000123;const r=run(a);
 assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,'1730000000:123000:ARRAY');assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
