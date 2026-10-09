import test from 'node:test';
import assert from 'node:assert/strict';
import {compile} from './compile-fixture.mjs';
import {perl} from '../bank-runtime/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
export const sources=[
 'sub inner{local @_=(4);print @_}sub outer{local @_=(3);inner(8);print @_}outer(1,2);',
 'sub f{my $n=shift;local @_=(7,$n);f($n-1) if $n>0;print @_}f(2);',

 'sub f{{local @_=(3,4);print @_}print @_}f(1,2);',
 'sub f{my $r=\\@_;{local @_;push @_,3;print @$r,@_}print @_}f(1,2);',
 '$x=9;sub f{for $x(1,2){local $x=3;return $x}}print f(),$x;',
 '$x=9;sub f{for $x(1,2){local $x=3;last}}f();print $x;',
 '$x=9;sub f{local $x=8;for $x(1,2){local $x=3;return $x}}print f(),$x;',
 '$x=1;{local ($x,$x)=(2,3);print $x;}print $x;',
 'my $r;@a=(1,2);my $old=\\@a;{local @a=(3,4);$r=\\@a;}print @$old,@$r,@a;',
 '%h=(a=>1);my $old=\\%h;{local %h=(a=>2);print $old->{a},$h{a};}print $h{a};',

 '$x=7;{local $x=3;print $x;}print $x;',
 '$x=7;{local $x=$x+1;print $x;}print $x;',
 '$x=7;my $r=\\$x;{local $x=3;print $$r,$x;$$r=8;}print $x;',
 'sub f{print $x}$x=1;{local $x=2;f();}f();',
 '$x=1;{local $x;print defined $x?1:0;$x=2;{local $x=3;print $x;}print $x;}print $x;',
 '$x=1;sub f{local $x=2;return $x}print f(),$x;',
 '$x=1;sub f{local $x=2;$x}print f(),$x;',
 '@a=(1,2);{local @a=(3,4);print @a;}print @a;',
 '%h=(a=>1);{local %h=(a=>2);print $h{a};}print $h{a};',
 '$x=1;@a=(2,3);{local ($x,@a)=(4,5,6);print $x,@a;}print $x,@a;',
 'package A;our $x=1;{package B;local $x=2;print $A::x,$B::x;}print $x;',
 '$x=1;for my $i(1,2,3){local $x=$i;print $x;next;}print $x;',
 '$x=1;while(1){local $x=2;print $x;last;}print $x;',
 '$x=1;my $n=0;while($n<2){local $x=2;$n++;print $x;redo if $n<2;}print $x;',
 'sub f{my $n=shift;local $x=$n;f($n-1) if $n>0;print $x} $x=9;f(3);print $x;',
 'local $x=2;print $x;',
];
for(const source of sources)test('M24 local matches Perl: '+source,()=>{
 const r=compile(source,{maxTstates:300_000_000,inspect(f){assert.deepEqual(checkBankOwnership(f.memory,f.symbols).problems,[]);}});
 assert.equal(r.compileError,0);assert.equal(r.runtimeError,0);assert.equal(r.output,perl(source));
});
for(const source of ['my $x;local $x;','my @a;local @a;','my %h;local %h;'])test('M24 rejects local on lexical storage: '+source,()=>assert.notEqual(compile(source).compileError,0));
