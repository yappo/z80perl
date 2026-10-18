import test from 'node:test';
import {fixture,add,pause,owners,release} from './fixture.mjs';
for(const [name,code] of [
 ['wide','my $n=9223372036854775807;my @a=($n,$n+1,$n*3);print join(":",@a);'],
 ['float','my $n=1.25;my $s="1.234567890123456";print $n+$s;'],
 ['numeric-error','my $n=1.25;eval {$n/0};print $@;'],
 ['eval','my $c=eval "sub {1.25+9223372036854775807}";print $c->();'],
 ['version','my $v=version->new("v1.2.3");print $v->normal(),$v->numify();'],
 ['version-error','eval {require v6.0.0};print $@;'],
])test('M39 reclaims all records '+name,()=>{
 const f=fixture([code],add+'\nlive:\nNOP',{pages:256,maxTstates:180_000_000});pause(f);owners(f);release(f);
});
test('M39 retains the live directory cache across repeated ordinary object destruction',()=>{
 const f=fixture(['my $i=0;while($i<12){my $v=bless {},"A";my @a=(1,2,3,4,5);$i++;}'],add+'\nlive:\nNOP',{pages:256,maxTstates:250_000_000});pause(f);owners(f);release(f);
});
