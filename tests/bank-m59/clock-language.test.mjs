import test from 'node:test';import assert from 'node:assert/strict';
import{ExecutionSession,imageText,metadata,source,run,s}from'../bank-b6/fixture.mjs';
import{checkBankOwnership}from'../../tools/shared/bank-inspect.mjs';
for(const [name,ms,code,out]of[
 ['core',1730000000123,'print time,":",time(),":",CORE::time();','1730000000:1730000000:1730000000'],
 ['core-reference',1730000000123,'my$r=\\&CORE::time;print $r->();','1730000000'],
 ['negative',-1001,'print time;','18446744073709551614'],
 ['after-32-bit',4294967296123,'print time;','4294967296'],
 ['negative-fraction',-1001,'print Time::HiRes::time()==(-2+999000/1000000)?"ok":"bad";','ok'],
 ['zero',0,'print time;','0'],
 ['fraction',1730000000123,'print Time::HiRes::time()==1730000000.123?"ok":"bad";','ok'],
 ['timeofday',1730000000123,'my@t=Time::HiRes::gettimeofday();print join ":",@t;','1730000000:123000'],
 ['timeofday-negative',-1001,'my@t=Time::HiRes::gettimeofday();print join ":",@t;','-2:999000'],
 ['timeofday-scalar',1730000000123,'print scalar(Time::HiRes::gettimeofday())==1730000000.123?"ok":"bad";','ok'],
])test('M59 clock language '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:120000000});a.machine.clock.now=()=>ms;
 const r=run(a);assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,out);assert.equal(r.stderr,'');assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
test('M59 core time reads actual wall clock',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source('print time;')],{maxTstates:120000000});const before=Math.floor(Date.now()/1000),r=run(a),after=Math.floor(Date.now()/1000);
 assert.equal(r.exitCode,0,r.stderr);assert(Number(r.stdout)>=before&&Number(r.stdout)<=after);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
test('M59 time is evaluated for every execution, not constant-folded',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source('my$n=0;while($n<3){print time,":";$n++;}')],{maxTstates:150000000});let ms=1730000000000,calls=0;
 a.machine.clock.now=()=>{calls++;const value=ms;ms+=1000;return value;};const r=run(a);
 assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,'1730000000:1730000001:1730000002:');assert.equal(calls,3);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
