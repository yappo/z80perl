import test from 'node:test';
import {fixture,add,pause,owners,release} from './fixture.mjs';
for(const [name,code] of [
 ['builtin-operands','sub f {my $n=0;while($n<2){$n++;next if $n==1;print chr(65)}}f();'],
 ['escaped-global-collections','my $f=eval q{our @a=(7,8);our %h=(x=>9);sub {my $a=\\@a;my $h=\\%h;print @a[0,1],@h{"x"},$#a,$a->[0],$h->{x}}};delete $main::{a};delete $main::{h};$f->();$f=undef;'],
 ['mutable-constant','BEGIN {my $x=7;$P::{C}=\\$x}sub f{$_[0]=8}f(P::C());print P::C();'],
 ['stub-deleted','my $r=\\&P::f;delete $P::{f};$r=undef;'],
 ['simple','sub f {7} print f();'],
 ['recursive','sub f {$_[0] ? f($_[0]-1) : 7} print f(2);'],
 ['mutual','sub a {$_[0]? b($_[0]-1):7}sub b {a($_[0])}print a(2);'],
 ['array-constant','BEGIN {my $a=[7,8];$P::{C}=\\$a}my $r=P::C();print $r->[1];'],
 ['code-constant','BEGIN {my $f=sub {7};$P::{C}=\\$f}my $r=P::C();print $r->();'],
 ['collection-code','BEGIN {my $a=[sub {7}];$P::{C}=\\$a}my $r=P::C();print $r->[0]->();'],
 ['eval-child','my $f=eval q{sub {my $n=7;sub {$n+1}}};my $g=$f->();$f=undef;print $g->();$g=undef;'],
 ['eval-named','eval q{our $x=7;sub f {$x+1}};print f();'],
 ['deleted','sub P::f {7}delete $P::{f};print P::f();'],
 ['package-alias','package A;our $x=2;package B;our $x=7;package main;*A::=*B::;print $A::x;my $n="A::x";print $$n;'],
])test('M42 code roots reclaim '+name,()=>{const f=fixture([code],add+'\nlive:\nNOP',{pages:256,maxTstates:220_000_000});pause(f);owners(f);release(f);});
