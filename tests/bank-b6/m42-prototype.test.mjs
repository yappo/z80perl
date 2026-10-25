import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m42/reference.mjs';
const cases=[
 ['scalar-array','sub f ($) {print $_[0]}my @a=(4,5);f(@a);'],
 ['scalar-call','sub f ($) {print $_[0]}sub g {wantarray?(4,5):7}f(g());'],
 ['bare-precedence','sub f ($) {$_[0]+10}print f 2+3,":",f 2>3;'],
 ['reference-bypass','sub f ($) {print scalar @_,":",join(",",@_)}my @a=(4,5);my $f=\\&f;$f->(@a);'],
 ['amp-bypass','sub f ($) {print scalar @_,":",join(",",@_)}my @a=(4,5);&f(@a);'],
 ['method-bypass','package A;sub f ($) {print scalar @_}package main;A->f(1,2);'],
 ['anonymous','my $f=sub ($) {print scalar @_};$f->(1,2);'],
 ['eval','my $f=eval(q(sub ($) {7}));print $@;print $f->();'],
 ['parenthesized','sub f ($){print $_[0]}f((1,2));'],
 ['empty-parenthesized','sub f ($){print defined($_[0])?1:0}f(());'],
 ['redefine','sub f($){1}sub f(){2}'],
 ['remove-prototype','sub f($){1}sub f{2}'],
 ['add-prototype','sub f{1}sub f($){2}'],
 ['glob-replace','*f=sub($){1};*f=sub(){2};'],
 ['unpublished','f(1,2);sub f ($){print scalar @_}'],
];
for(const [name,code] of cases)test('M42 scalar prototype '+name,async()=>{
 const ref=reference('prototype-'+name,code);assert.equal(ref.status,0,ref.stderr);
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:150_000_000});const r=run(x);
 assert.equal(r.status,'normal',JSON.stringify({stderr:r.stderr,exit:r.exitCode}));assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});

for(const [name,code,prefix]of [
 ['few','sub f($){1} f();','Not enough arguments for main::f'],
 ['many','sub f($){1} f(1,2);','Too many arguments for main::f'],
 ['many-grouped','sub f($){1} f((1,2),3);','Too many arguments for main::f'],
])test('M42 prototype arity '+name,async()=>{
 const ref=reference('prototype-'+name,code);assert.notEqual(ref.status,0);assert.ok(ref.stderr.startsWith(prefix));
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:150_000_000});const r=run(x);
 assert.equal(r.status,'abnormal',JSON.stringify(r.stderr));assert.equal(r.stdout,'');assert.ok(r.stderr.startsWith(prefix+' at case.pl line 1'),r.stderr);
 // Perl also supplies a near-token excerpt; that diagnostic detail is not
 // yet implemented. Do not count this as exact stderr equality.
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
