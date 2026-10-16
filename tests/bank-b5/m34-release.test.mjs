import test from 'node:test';
import {fixture,add,pause,owners,release} from './fixture.mjs';
for(const [name,code] of [
 ['native references','my $r=UNIVERSAL->can("isa");print $r->([],"ARRAY");'],
 ['inherited closure','package A;my $n=4;sub f{++$n}package B;our @ISA=("A");package main;my $r=B->can("f");print B->f(),$r->();'],
 ['local inheritance','package A;sub f{1}package B;sub f{2}package C;our @ISA=("A");package main;{local @C::ISA=("B");print C->f()}print C->f();'],
 ['version error','package A;our $VERSION=1;package main;eval{A->VERSION(2)};print $@;'],
 ['CODE method','my $r=sub{print ref $_[0]};my $x=[];$x->$r();'],
])test('M34 releases all owners after '+name,()=>{
 const f=fixture([code],add+'\nlive:\nNOP');pause(f);owners(f);release(f);
});
