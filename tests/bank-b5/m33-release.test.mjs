import test from 'node:test';
import {fixture,add,pause,owners,release} from './fixture.mjs';
for(const [name,code] of [
 ['missing name','my $n="missing";eval{$n->()};print $@;'],
 ['root stash','our $x=3;my $h=*main::{HASH};print exists $h->{x};'],
 ['shared GP','our $x=3;*y=*x;{local *y;$y=4}print $x;'],
 ['nested stashes','package A::B;sub f{7}package main;my $r=*{$A::B::{f}}{CODE};print $r->();'],
 ['old stub','my $r=\\&f;*f=sub{7};*f=sub{8};print $r->();'],
 ['warning continuation','sub f(){1}$SIG{__WARN__}=sub{print $_[0]};*f=sub{2};'],
 ['tail local','our $x=3;sub g{print $x}sub f{local *x;$x=4;goto &g}f();'],
])test('M33 releases all owners after '+name,()=>{
 const f=fixture([code],add+'\nlive:\nNOP');pause(f);owners(f);release(f);
});
