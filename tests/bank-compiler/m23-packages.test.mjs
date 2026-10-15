import test from 'node:test';
import assert from 'node:assert/strict';
import {spawnSync} from 'node:child_process';
import {compile} from './compile-fixture.mjs';
import {perl,set} from '../bank-runtime/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';

export const sources=[
 'print 1;', 'package A', 'package A {package B} print __PACKAGE__;',
 'package A;our (undef,$x)=(1,2);print $x;',
 'package A;our $x=1;for our $x (2,3){print $x}print $x;',
 'package A;my $x=1;package B;for our $x ($x,$x+1){print $x}print $x;',
 'package A;our $x=1;for $x (2,3){print $x}print $x;',
 'package A;our $ENV=1;package B;print $ENV;',
 'package A;sub _{1}package B;print _();',
 'package A;sub f{our $x=1;return sub{++$x}}my $c=f();package B;print $c->(),$A::x;',
 'package A;print scalar(our @a);',
 'package A;our @a=(1,2);print our @a;',
 'package A;our $x=2;{my $x=7;package B;our $x=$x+1;print $x;}print $x,$B::x;',
 'package A;our $x=1;package B;my $n=(our $x=2,$x);print $n,$A::x,$B::x;',
 'package A;sub f(){1}{package B;sub f(){2}print f}print f;',
 'package A {sub f(){1}print f;}sub f(){2}print f;',
 'package A;sub f{1}my $old=\\&f;sub f{2}package B;sub f{3}print $old->(),A::f(),f();',

 'package A; $x=1;package B;$x=2;print $A::x,$B::x;',
 '$x=1;package A;$x=2;print $main::x,$::x,$x;',
 'package A;$x=1;{package B;$x=2;print $x;}print $x;',
 'package A {$x=1;print __PACKAGE__;}print __PACKAGE__,$A::x;',
 'package A;{package B;{package C;print __PACKAGE__;}print __PACKAGE__;}print __PACKAGE__;',
 'package A;my $x=2;package B;print $x;{$x=3;}print $x;',
 'package A;our $x=1;package B;print $x,$A::x;',
 'package A;our $x=1;{package B;our $x=2;print $x;}print $x,$B::x;',
 'package A;my $x=1;package B;our $x=$x+2;print $x,$B::x;',
 'package A;our $x=1;package B;our $x=$x+2;print $x,$A::x,$B::x;',
 'package A;$x=7;our $x;print $x;our $x;print $x;',
 'package A;our ($x,@a,%h)=(1,2,3);print $x,@a,scalar %h;',
 'package A;our @a=(1,2);package B;print @a;our %h=(k=>3);package C;print $h{k};',
 'package A;our ($x,$y,)=(1,2);package B;print $x,$y;',
 'package A;our $_=4;package B;print $_,$main::_;',
 'package A;@_=(1,2);print @main::_;sub B::f{print __PACKAGE__,scalar @_}B::f(3);',
 'package A;sub f{1}package B;sub f{2}print A::f(),f();',
 'package A;sub f{print __PACKAGE__}package B;my $f=\\&A::f;$f->();',
 'package A;sub f(){7}package B;sub f(){8}print A::f,B::f;',
 'package A;my $n=1;sub B::f{$n++;return $n}package C;print B::f(),B::f();',
 'package A;our $x=4;my $f=sub{$x++};package B;print $f->(),$A::x;',
 'package A;our $x=1;{my $x=2;print $x;}print $x;',
 'package A::B;$x=3;print $A::B::x;sub f{4}print A::B::f();',
 '$Foo::x=3;print $main::Foo::x;$main::main::x=4;print $main::x;',
 'package main::Foo;$x=5;print __PACKAGE__,$Foo::x;package ::Bar;$x=6;print __PACKAGE__,$Bar::x;',
 'package A;$x=3;print "$A::x:${A::x}:$::x";',
 'package A;@a=(1,2);%h=(a=>3);print $A::a[0],$#A::a,$A::h{a};',
 'package A;$a=9;$b=8;print sort {$a<=>$b} (3,1,2);print $a,$b;',
 'package A;$_=7;print map {$_+1} (1,2);print $_;',
 'if(0){package A;$x=1} $x=2;print $main::x,defined $A::x;',
 'package A;sub f{package B;return __PACKAGE__}print f(),__PACKAGE__;',
 'package A::;our $x=3;print $A::x,__PACKAGE__;',
];
for(const source of sources)test('M23 package semantics match Perl 5.44.0: '+source,()=>{
 const r=compile(source,{maxTstates:300_000_000,inspect(f){assert.deepEqual(checkBankOwnership(f.memory,f.symbols).problems,[]);}});
 assert.equal(r.compileError,0);assert.equal(r.runtimeError,0);assert.equal(r.output,perl(source));
});

for(const source of [
 'our undef;', 'my $A::x=1;', 'our $A::x;', 'package;', 'package A 1;',
 'package A { our $x=1;', 'package A;our ($x,1);',
])test('M23 rejects malformed or deferred syntax and releases partial state: '+source,()=>{
 const r=compile(source,{inspect(f){assert.deepEqual(checkBankOwnership(f.memory,f.symbols).problems,[]);}});
 assert.notEqual(r.compileError,0);assert.equal(r.output,'');
});
for(const name of ['B32_NAMESPACE','BF_NAMESPACE','V32_NAMESPACE'])test('M23 releases a partial namespace declaration when '+name+' is exhausted',()=>{
 const r=compile('package A;our $x=1;print $x;',{before:set(name+'+4',0)});
 assert.equal(r.compileError,7);assert.equal(r.output,'');
});

for(const length of [27,28,255,256])test('M23 resolves complete package names of '+length+' ASCII bytes',()=>{
 const name='P'.repeat(length),source=`package ${name};our $x=9;sub f{$x}package main;print ${name}::f();`;
 const r=compile(source,{maxTstates:300_000_000});assert.equal(r.compileError,0);assert.equal(r.runtimeError,0);assert.equal(r.output,perl(source));
});
for(const budget of [1,2,4,8])test('M23 releases package buffers after '+budget+' further buffer identities',()=>{
 const r=compile('package A;our $x=1;{package B;our $y=2;}print $x;',{before:set('BF_NAMESPACE+4',0x100000000-budget)});
 assert.equal(r.compileError,7);assert.equal(r.output,'');
});

for(const name of ['_','ENV','INC','SIG','ARGV','ARGVOUT','STDIN','STDOUT','STDERR'])test('M23 distinguishes our from the default main lookup for '+name,()=>{
 const source=`package A;our $${name}=7;print defined $main::${name}?$main::${name}:"U",":",defined $A::${name}?$A::${name}:"U";`;
 const r=compile(source);assert.equal(r.compileError,0);assert.equal(r.runtimeError,0);assert.equal(r.output,perl(source));
});
