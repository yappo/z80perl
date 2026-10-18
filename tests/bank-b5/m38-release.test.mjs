import test from 'node:test';
import {fixture,add,pause,owners,release} from './fixture.mjs';
for(const [name,code] of [
 ['repeat',String.raw`my $i=0;while($i<8){eval '$i++';}`],
 ['generated-closure',String.raw`my $c=eval 'my $x=3;sub{$x++}';print $c->();$c=undef;`],
 ['lexical-update',String.raw`my $x=2;eval '$x++';print $x;`],
 ['syntax',String.raw`eval 'my = ;';print length($@)>0?1:0;`],
 ['nested',String.raw`my $x=2;eval q{eval '$x++'};print $x;`],
 ['replace-e',String.raw`my $s='aa';$s =~ s/a/'X'/ge;print $s;`],
 ['replace-ee',String.raw`my $x=2;my $s='aa';$s =~ s/a/'$x++'/gee;print $s;`],
 ['named-generated',String.raw`eval 'sub made {7}';print made();`],
])test('M38 reclaims all records '+name,()=>{
 const f=fixture([code],add+'\nlive:\nNOP',{pages:256,maxTstates:160_000_000});pause(f);owners(f);release(f);
});
