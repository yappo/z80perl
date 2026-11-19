import test from 'node:test';import assert from 'node:assert/strict';
import{ExecutionSession,imageText,metadata,source,run,s}from'../bank-b6/fixture.mjs';
import{reference}from'../../tools/m41/reference.mjs';
import{checkBankOwnership}from'../../tools/shared/bank-inspect.mjs';
for(const[name,code]of[
 ['disabled','BEGIN{$^H|=512}if(0){alarm 5}print "ok";'],
 ['uncalled','BEGIN{$^H|=512}sub f{alarm 1}print "ok";'],
 ['core','BEGIN{$^H|=512}if(0){CORE::alarm(1)}print "ok";'],
])test('M59 parses unavailable alarm '+name,async()=>{
 const p=reference('m59-alarm-'+name,code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:100000000}),r=run(a);
 assert.equal(r.exitCode,p.status,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
test('M59 alarm execution reports unsupported instead of pretending to schedule a signal',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source('alarm 0;print "bad";')],{maxTstates:100000000}),r=run(a);
 assert.equal(r.exitCode,32);assert.equal(r.stdout,'');assert.match(r.stderr,/Z80 unsupported syntax/);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
