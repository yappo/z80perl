import test from 'node:test';
import {fixture,add,pause,owners,release} from './fixture.mjs';
for(const [name,code]of [
 ['hash-scope','BEGIN {$^H{x}=7;}{BEGIN {$^H{x}=8;}}print 1;'],
 ['caller','BEGIN {$^H{x}=7;}sub f {my @c=caller(0);print $c[10]->{x};}f();'],
 ['eval','BEGIN {$^H|=1024;$^H{x}=7;}eval q{$x=1};print $@;'],
 ['generated','BEGIN {$^H{x}=7;}my $r=eval q{sub {my @c=caller(0);print $c[10]->{x};}};$r->();$r=undef;'],
 ['magic-reference','BEGIN {my $r=\\$^H;$$r=2;my $h=\\%^H;$h->{x}=7;}print 1;'],
 ['version','use v5.44;eval q{use v5.12};print $@;'],
])test('M40 reclaims all records '+name,()=>{
 const f=fixture([code],add+'\nlive:\nNOP',{pages:256,maxTstates:180_000_000});pause(f);owners(f);release(f);
});
