import test from 'node:test';
import assert from 'node:assert/strict';
import path from 'node:path';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
for(const[name,code]of[
 ['unknown','my$r=mro::get_linear_isa("MissingClass");push @$r,"X";print join ":",@$r;'],
 ['diamond','package A;sub f{};package B;our@ISA=("A");package C;our@ISA=("A");package D;our@ISA=("B","C");package main;print join ":",@{mro::get_linear_isa("D")};'],
 ['explicit-dfs','package A;sub f{};package B;our@ISA=("A");package main;print join ":",@{mro::get_linear_isa("B","dfs")};'],
 ['readonly','package A;sub f{};package main;my$r=mro::get_linear_isa("A");eval{push @$r,"X"};print $@;'],
 ['change','package A;sub f{};package B;our@ISA=("A");package main;my$r=mro::get_linear_isa("B");@B::ISA=();print join(":",@$r),";",join(":",@{mro::get_linear_isa("B")});'],
 ['bootstrap','mro::bootstrap();print join ":",@{mro::get_linear_isa("Unknown")};'],
 ['slice-map','package A;sub f{}package B;our@ISA=("A");package main;my$r=mro::get_linear_isa("B");print map{$_}@{$r}[1..$#$r];'],
 ['element-write','package A;sub f{}package B;our@ISA=("A");package main;my$r=mro::get_linear_isa("B");$r->[0]="C";print @$r;'],
 ['element-grow','package A;sub f{}package B;our@ISA=("A");package main;my$r=mro::get_linear_isa("B");eval{$r->[2]="C"};print $@;'],
])test('M59 mro DFS '+name,async()=>{
 const prefix='BEGIN{unshift @INC,q{'+path.resolve('build/m0/reference/perl-5.44.0/lib')+'}}use mro ();';
 const p=reference('m59-mro-'+name,prefix+code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:180000000}),r=run(a);
 assert.equal(r.exitCode===0,p.status===0,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
