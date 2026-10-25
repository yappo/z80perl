import test from 'node:test';
import {fixture,add,pause,owners,release} from './fixture.mjs';
const enable='BEGIN {${^WARNING_BITS}=pack("H*","0000000400000000000004");}';
for(const [name,code]of [
 ['mask-scope',enable+'{BEGIN {${^WARNING_BITS}="";}}my $x;print $x+1;'],
 ['runtime-mask','${^WARNING_BITS}="a";{local ${^WARNING_BITS}="b";}print 1;'],
 ['caller',enable+'sub f {my @c=caller(0);return $c[9];}print length(f());'],
 ['eval',enable+'print eval q{my $x; $x+1;};'],
 ['hook',enable+'my $x;$SIG{__WARN__}=sub {$x=7;};print $x+1;'],
 ['print-hook',enable+'$SIG{__WARN__}=sub {print "hook:",$_[0]};my $x;print "a",$x,"b";'],
 ['compile-warning','BEGIN {$SIG{__WARN__}=sub {print $_[0]};}sub f () {1}sub f () {2}print f();'],
 ['destroy','package A;sub DESTROY {${^WARNING_BITS}="changed";$^W=1;}package main;${^WARNING_BITS}="before";my $x=bless {},"A";$x=undef;print $^W;'],
])test('M41 reclaims all records '+name,()=>{
 const f=fixture([code],add+'\nlive:\nNOP',{pages:256,maxTstates:220_000_000});pause(f);owners(f);release(f);
});
