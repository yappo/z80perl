import test from'node:test';import assert from'node:assert/strict';import{ExecutionSession,imageText,metadata,source,run,s}from'../bank-b6/fixture.mjs';import{reference}from'../../tools/m41/reference.mjs';import{checkBankOwnership}from'../../tools/shared/bank-inspect.mjs';
const cls='package A;sub TIEHASH {bless $_[1],$_[0]}sub FETCH {$_[0]->{$_[1]}}sub STORE {$_[0]->{$_[1]}=$_[2]}package main;';
for(const[name,code]of [
 ['caller',cls+'package A;sub FETCH {my@c=caller(1);return $c[3]//"outside"}package main;sub f {my%h;tie %h,"A",{};print $h{x}}f();'],
 ['nested-magic',cls+'package B;sub TIEHASH {bless {},$_[0]}sub FETCH{my@c=caller(2);return $c[3]}package A;sub FETCH {my%h;tie %h,"B";return $h{x}}package main;sub f {my%h;tie %h,"A",{};print $h{x}}f();'],
 ['exists',cls+'package A;sub EXISTS {exists $_[0]->{$_[1]}}package main;my%h;tie %h,"A",{x=>undef};print exists($h{x})?1:0,exists($h{y})?1:0;'],
 ['delete',cls+'package A;sub DELETE {delete $_[0]->{$_[1]}}package main;my%h;tie %h,"A",{x=>7};print delete($h{x}),":",defined($h{x})?1:0;'],
 ['constructor',cls+'my%h;my$r=tie %h,"A",{x=>7};print ref($r),":",ref(tied %h);'],
 ['fetch',cls+'my%h;tie %h,"A",{x=>7};print $h{x},":",defined($h{y})?1:0;'],
 ['store',cls+'my%h;tie %h,"A",{};$h{x}=42;print $h{x};'],
 ['arguments',cls+'sub f {$_[0]=8}my%h;tie %h,"A",{x=>3};f($h{x});print $h{x};'],
 ['two',cls+'my%a;my%b;tie %a,"A",{x=>2};tie %b,"A",{x=>3};$a{x}=$b{x};print $a{x},$b{x};'],
 ['exception',cls+'package A;sub FETCH{die "fetch failed\\n"}package main;my%h;tie %h,"A",{};eval {print $h{x}};print $@;'],
 ['self','package A;sub TIEHASH{bless \\%main::h,$_[0]}package main;our%h;eval{tie %h,"A"};print $@;'],
 ['parentheses',cls+'my%h;tie(%h,"A",{x=>1});print ref(tied(%h)),":",$h{x};'],
])test('M59 tied hash '+name,async()=>{const p=reference('m59-tie-'+name,code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000}),r=run(a);assert.equal(r.stdout,p.stdout,r.stderr);assert.equal(r.stderr,p.stderr);assert.equal(r.exitCode===0,p.status===0);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);});
