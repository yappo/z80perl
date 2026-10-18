import test from 'node:test';
import {fixture,add,pause,owners,release} from './fixture.mjs';
for(const [name,code] of [
 ['compiled','my $r=qr/(a|ab)+/;print "abaa" =~ $r;'],
 ['dynamic','my $p="(a)";print "ab" =~ $p;'],
 ['captures','"a" =~ /(a)/;{"b" =~ /(b)/;print $1}print $1;'],
 ['capture-ref','"a" =~ /(a)/;my $r=\\$1;print $$r;'],
 ['exception','my $p="(";eval{"a" =~ $p};print "end";'],
 ['backtrack','print "aaaaac" =~ /(a|aa)*b/?1:0;'],
 ['closure','my $r=qr/a/;my $f=sub{"a" =~ $r};print $f->();'],
 ['destructor','package A;sub DESTROY{"b" =~ /(b)/;print $1}package main;"a" =~ /(a)/;{my $x=bless {},"A"}print $1;'],
])test('M36 reclaims all records after '+name,()=>{
 const f=fixture([code],add+'\nlive:\nNOP',{pages:256});pause(f);owners(f);release(f);
});
