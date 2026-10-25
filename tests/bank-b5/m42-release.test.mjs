import test from 'node:test';
import {fixture,add,pause,owners,release} from './fixture.mjs';
for(const [name,code]of [
 ['prototype','sub f($){print $_[0]}my @a=(1,2);f(@a);'],
 ['quoted-elements','my @a=(7);my %h=(x=>8);print "$a[0]:$h{x}";'],
 ['nested-quote','my %h=(x=>7);my @a=("x");print "$h{qq{$a[0]}}";'],
 ['eval-quote-error','eval q{my @a;print "$a[0+]";};print length($@)>0?1:0;'],
 ['eval-prototype-error','eval q{sub f($){1}f();};print length($@)>0?1:0;'],
])test('M42 reclaims all records '+name,()=>{
 const f=fixture([code],add+'\nlive:\nNOP',{pages:256,maxTstates:220_000_000});pause(f);owners(f);release(f);
});
