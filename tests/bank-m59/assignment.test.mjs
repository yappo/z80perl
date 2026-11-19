import test from'node:test';import assert from'node:assert/strict';import{ExecutionSession,imageText,metadata,source,run,s}from'../bank-b6/fixture.mjs';import{reference}from'../../tools/m41/reference.mjs';import{checkBankOwnership}from'../../tools/shared/bank-inspect.mjs';
for(const[name,code]of [
 ['declaration-ref','local *_=\\my $a;$_=7;print $a;'],
 ['subst','my$x;($x="abc")=~s/b/B/;print $x;'],
 ['subst-e','my$x;my$y="new";($x="abc")=~s/b/$y/e;print $x;'],
 ['reference','my$x;my$r=\\($x=7);$$r=8;print $x;'],
 ['increment','my$x;($x=7)++;print $x;'],
])test('M59 assignment lvalue '+name,async()=>{const p=reference('m59-assign-'+name,code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000}),r=run(a);assert.equal(r.stdout,p.stdout,r.stderr);assert.equal(r.stderr,p.stderr);assert.equal(r.exitCode===0,p.status===0);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);});
