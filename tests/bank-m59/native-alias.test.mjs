import test from'node:test';import assert from'node:assert/strict';import{ExecutionSession,imageText,metadata,source,run,s}from'../bank-b6/fixture.mjs';import{checkBankOwnership}from'../../tools/shared/bank-inspect.mjs';
for(const[name,code,out]of[
 ['direct','*foo=\\&builtin::blessed;print foo(bless {},"A");','A'],
 ['stash','List::Util::bootstrap();my$b=\\%{"builtin::"};*foo=\\&{$b->{blessed}};print foo(bless {},"A");','A'],
 ['loop','List::Util::bootstrap();my$b=\\%{"builtin::"};*$_=\\&{$b->{$_}} for(qw(blessed refaddr reftype weaken unweaken));print blessed(bless {},"A");','A'],
 ['original-aliases','List::Util::bootstrap();package Scalar::Util;my$b=\\%{"builtin::"};*$_=\\&{$b->{$_}} for(qw(blessed refaddr reftype weaken unweaken));*isweak=\\&{$b->{is_weak}};print blessed(bless {},"A");','A'],
 ['prototype','sub foo($){} *foo=\\&builtin::blessed;print foo(bless {},"A");','A'],
])test('M59 native alias '+name,async()=>{let a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:150000000});let r=run(a);assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,out);assert.equal(r.stderr,'');assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);});
