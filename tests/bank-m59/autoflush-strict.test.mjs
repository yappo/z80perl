import test from 'node:test';import assert from 'node:assert/strict';
import{ExecutionSession,imageText,metadata,source,run,s}from'../bank-b6/fixture.mjs';
import{reference}from'../../tools/m41/reference.mjs';import{checkBankOwnership}from'../../tools/shared/bank-inspect.mjs';
for(const[name,code]of[
 ['package','BEGIN{$^H|=1024}package P;my$old=$|;$|=1;print $old,":",$|;'],
 ['local','BEGIN{$^H|=1024}package P;$|=0;{local$|=1;print $|;}print $|;'],
 ['selected','BEGIN{$^H|=1024}package P;my$old=select STDERR;$|=1;select $old;print $|;select STDERR;print $|;select $old;'],
])test('M59 autoflush under strict '+name,async()=>{
 const p=reference('m59-autoflush-'+name,code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:120000000}),r=run(a);
 assert.equal(r.stdout,p.stdout,r.stderr);assert.equal(r.stderr,p.stderr);assert.equal(r.exitCode===0,p.status===0);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
