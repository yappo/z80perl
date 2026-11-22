import test from 'node:test';
import assert from 'node:assert/strict';
import {spawnSync} from 'node:child_process';
import {compile} from './compile-fixture.mjs';
import {perl,set} from '../bank-runtime/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';

// These are complete sources: only the Z80 lexer/parser builds their OPs.
export const sources=[
 '(undef,$x)=(7,8);print $x;',
 '((undef),$x)=(1,2);print $x;',
 '(undef)=7;print 1;',
 '(undef,undef)=();print 1;',
 'print((undef,$x)=(7,8));',
 'print scalar((undef,$x)=(7,8,9));',
 'print join(":",map {defined $_?$_:"U"} ((undef,$x)=()));',
 'print join(":",map {defined $_?$_:"U"} ((undef,undef)=(1)));',
 '$z=1;print((undef,$z)=($z,2));print $z;',
 '$z=1;for((undef,$x)=($z,2)){$_=9}print $z,$x;',
 'my @r;$z=1;@r=((undef,$x)=($z,2));$z=3;print @r;',
 'my @a=(3,4);for((undef,$x)=($a[0],2)){$_=9}print @a,$x;',
 'my $s="abc";for((undef,$x)=(substr($s,0,1),2)){$_="X"}print $s,$x;',
 'my $x=0;(undef,$y)=(++$x,++$x);print $x,$y;',
 'my $i=0;my @a;(undef,$a[$i++])=(++$i,++$i);print $i,join(":",map {defined $_?$_:"U"} @a);',
 'my $i=0;my @a;($a[$i++])=(++$i);print $i,@a;',
 'my $i=0;my @a;($a[$i++],$x)=(++$i,$i);print $i,@a,$x;',
 'my $x=1;($y,my $x=7)=($x,2);print $x,$y;',
 'my %h=(a=>1);(undef,$x)=($h{a},2);for((undef,$x)=($h{a},3)){$_=9}print $h{a},$x;',
 'sub nested{(undef,my $n)=(4,5);return $n}my @a;(undef,$a[nested()])=(1,2);print $a[5];',
 '(undef,my $x)=(1,2);print $x;',
 'my $x=10;(my $x,$y)=($x,20);print $x,$y;',
 'my @a=(7,8);(undef,my @a)=@a;print @a;',
 'my $x=1;(my $x,$y)=($x,$x);print $x,$y;',
 '(my $x=1,$y)=(2,3);print $x,$y;',
 '(my @a,$x)=(1,2);print @a,defined $x;',
 '(undef,my @a,$x)=(1,2,3);print @a,defined $x;',
 'print((undef,my @a,undef)=(1,2,3));',
 '(undef,my %h)=(0,a=>1,b=>2);print $h{a},$h{b};',
 'my ($x,@a)=(1,2,3);print $x,@a;',
 'my ($x,%h)=(1,a=>2,b=>3);print $x,$h{a},$h{b};',
 'my (@a,$x)=(1,2);print @a,defined $x;',
 'my (%h,$x)=(a=>1);print $h{a},defined $x;',
 'my ($x,@a,%h);print defined $x,scalar @a,scalar %h;',
 'my (undef,$x)=(1,2);print $x;',
 'my (undef,undef)=();print 1;',
 'my ($x,$x)=(1,2);print $x;',
 'my $n=0;while($n<3){(undef,my @p)=($n,++$n);print @p;}print defined $p[0];',
 'sub properties{(undef,my @properties)=@_;return @properties}print properties("Class",1,2);',
 'sub properties{(undef,my @properties)=@_;$properties[0]++;return @properties}my $x=4;print properties("Class",$x);print $x;',
 'sub capture{(undef,my @properties)=@_;return sub{@properties}}my $f=capture("Class",1,2);print $f->();',
 'sub recur{(undef,my @p)=@_;return @p if $p[0]==0;return recur("Class",$p[0]-1),@p}print recur("Class",2);',
 'sub props{(undef,my @p)=@_;return @p}print props(),props(1),props(1,2);',
 'print(1,);print [1,]->[0];',
 'print(1,,2,,);',
 'print scalar(1,);',
 'my @a=(1,2,);print @a;',
 'my %h=(a=>1,b=>2,);print $h{a},$h{b};',
 'my $a=[1,2,];my $h={a=>1,b=>2,};print @$a,$h->{a},$h->{b};',
 'my ($x,$y,)=(1,2,);print $x,$y;',
 'my ($x,,$y,,)=(1,2);print $x,$y;',
 '(undef,my @p,)=qw(a b c);print @p;',
 'sub f{print @_}f(1,2,);my $c=sub{print @_};$c->(3,4,);',
 'my @a;push(@a,1,2,);unshift(@a,0,);print @a;',
 'print join(":",1,2,);print index("abc","b",);print substr("abc",1,1,);',
 'print length("ab",,,);print defined(undef,);print scalar(1,);',
 'print((1?(2,3,):(4,5,)));',
 'my @a;print scalar(my @b);print scalar(my %h);',
// 2026-10-08: Adapted __m_new from Class::Accessor::Lite 0.08. Copyright 2008-2010 Kazuho Oku, Perl terms.
// https://fastapi.metacpan.org/v1/source/KAZUHO/Class-Accessor-Lite-0.08/lib/Class/Accessor/Lite.pm
 'sub make{my $klass=shift;return {(@_==1 && ref($_[0]) eq "HASH" ? %{$_[0]} : @_),};}my $a=make("Class",a=>1,b=>2,);my $b=make("Class",{a=>3,b=>4,},);print $a->{a},$a->{b},$b->{a},$b->{b};',
];
for(const source of sources)test('M22 list semantics match Perl 5.44.0: '+source,()=>{
 const r=compile(source,{maxTstates:300_000_000,inspect(f){assert.deepEqual(checkBankOwnership(f.memory,f.symbols).problems,[]);}});
 assert.equal(r.compileError,0);assert.equal(r.runtimeError,0);assert.equal(r.output,perl(source));
});
for(const source of [
 'sub U(){undef}(U,$x)=(1,2);', 'sub U(){undef}(U(),$x)=(1,2);', '(undef // undef,$x)=(1,2);',
 'undef=7;', '++undef;', '(1,$x)=(2,3);', 'my (1,$x)=(2,3);',
 'my ($x+$y)=(2);', 'my ($x,,)=;', '(undef,substr("abc",0,1))=(1,2);',
])test('M22 rejects invalid targets before execution and releases partial graphs: '+source,()=>{
 const reference=spawnSync('build/m0/reference/perl-5.44.0/perl',['-e',source],{encoding:'utf8'});
 assert.notEqual(reference.status,0);
 const r=compile(source);assert.notEqual(r.compileError,0);assert.equal(r.output,'');
});
for(const source of [
 'for((undef,$x)=(1,2)){$_=9}print $x;',
 'for((undef,$x)=()){$_=9}',
 '(undef,$x)=(1,1/0);print $x;',
])test('M22 releases original and frozen RHS owners on failure: '+source,()=>{
 const r=compile(source,{inspect(f){assert.deepEqual(checkBankOwnership(f.memory,f.symbols).problems,[]);}});
 assert.equal(r.compileError,0);assert.equal(r.runtimeError,source.includes('1/0')?14:10);
 const reference=spawnSync('build/m0/reference/perl-5.44.0/perl',['-e',source],{encoding:'utf8'});
 assert.notEqual(reference.status,0);assert.equal(r.output,reference.stdout);
});
for(const source of ['if(my @a){print 1;}','while(my %h){last;}','if((my @a,1)){print 1;}'])test('M22 retains the explicit condition-declaration boundary: '+source,()=>{
 const r=compile(source);assert.equal(r.compileError,32);assert.equal(r.output,'');
});
for(const name of ['O32_NAMESPACE','B32_NAMESPACE','V32_NAMESPACE'])test('M22 releases mixed declarations when '+name+' is exhausted',()=>{
 const r=compile('(undef,my $x,my @p)=(1,2,3);',{before:set(name+'+4',0)});
 assert.equal(r.compileError,7);assert.equal(r.output,'');
});
