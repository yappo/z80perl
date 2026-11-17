import test from 'node:test';
import assert from 'node:assert/strict';
import {spawnSync} from 'node:child_process';
import {fixture,add,release} from '../bank-b5/fixture.mjs';

for(const [name,code] of [
 ['shared class remains visible to another destructor',`our $a=bless {},"A";our $b=bless [$a],"B";sub B::DESTROY{print ref($_[0][0])}`],
 ['inherited destructor',`package A;our @ISA=("B");package B;sub DESTROY{print "I"}package main;our $o=bless {},"A";`],
 ['AUTOLOAD destructor',`package A;sub AUTOLOAD{print "A"}package main;our $o=bless {},"A";`],
 ['rebound package',`package Target;sub DESTROY{print "R"}package main;*Alias::=*Target::;our $o=bless {},"Alias";`],
 ['direct stash publication',`$A::{DESTROY}=sub{print "S"};our $o=bless {},"A";`],
])test('M54 shutdown preserves '+name,()=>{
 const ref=spawnSync('build/m0/reference/perl-5.44.0/perl',['-e',code]);assert.equal(ref.status,0,String(ref.stderr));
 const f=fixture([code],add,{pages:128});release(f);
 assert.equal(Buffer.from(f.machine.stdout).toString(),String(ref.stdout));
 assert.equal(Buffer.from(f.machine.stderr).toString(),String(ref.stderr));
});
