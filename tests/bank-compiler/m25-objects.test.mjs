import test from 'node:test';
import assert from 'node:assert/strict';
import {compile} from './compile-fixture.mjs';
import {perl} from '../bank-runtime/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
export const sources=[
 'my $x={};bless $x,"A";print ref($x);',
 'my $x=[];my $y=$x;bless $x,"A";print ref($y);bless $y,"B";print ref($x);',
 'my $x=3;my $y=\\$x;bless $y,"A";$x=4;print ref($y),$$y;my $z=$x;print ref(\\$z);',
 'my $x={};bless $x,"main::A";print ref($x);bless $x,"::B";print ref($x);',
 'package A;my $x=[];bless $x;print ref($x);',
 'my $x=[];bless($x,"");print ref($x);',
 'my $x=[];bless($x,undef);print ref($x);',
 'my $x=[];bless($x,123);print ref($x);',
 'my $x=sub{2};bless $x,"A";print ref($x),$x->();',
 'package A;sub f{print $_[0],$_[1]}package main;A->f(3);',
 'package A;sub f{print $_[0]}package main;my $c="A";$c->f;',
 'package A;sub f{print $_[0]}package main;my $c="A";my $m="f";$c->$m();',
 'package A;sub print{print 3}package main;A->print();',
 'package A;sub new{my $c=shift;bless {},$c;}sub n{$_[0]->{n}=3;}package main;my $o=A->new();$o->n();print $o->{n};',
 'package A;sub new{bless {},shift;}package main;print ref(A->new());',
 'package A;sub new{bless {},$_[0];}sub self{$_[0]}package main;print ref(A->new()->self());',
 'package A;sub f{return (2,3)}package main;my @a=A->f();my $b=A->f();print @a,$b;',
 'package A;sub f{$_[1]=4;print scalar @_;}package main;my $n=2;A->f($n);print $n;',
 'package A;sub f{$_[0]="B";}package main;my $c="A";$c->f();print $c;',
 'package A;sub f{print 1}package B;sub f{print 2}package main;my $o=bless {},"A";$o->f();bless $o,"B";$o->f();',
 'sub install{my $key=shift;*{"A::".$key}=sub{my $o=shift;$o->{$key}=shift if @_;return $o->{$key};};}install("x");install("y");my $o=bless {},"A";$o->x(3);$o->y(4);print $o->x(),$o->y();',
 'package B;sub f{print ref($_[0])}package main;my $o=bless {},"A";$o->B::f();',
 'sub f{print scalar caller;}f();',
 'package A;sub f{print scalar caller(0);}package B;my $x=A::f();',
 'package A;sub f{my @a=caller;print join(":",@a);}package B;A::f();',
 'package A;sub f{my $p=caller(0);print $p;}package B;A::f();',
 'package A;sub f{my $p=caller(1);print $p;}package B;sub g{A::f();}package C;B::g();',
 'sub f{print defined scalar caller(8);}f();print defined scalar caller;',
 'my @a=caller;print scalar @a;print defined scalar caller(0);',
 'sub f{my @x=caller(0);print scalar @x;}f();',
 'package A;sub B::f{print scalar caller;}package C;B::f();',
 'package A;sub f{my $s=sub{print scalar caller;};$s->();}package B;A->f();',
 'package A;sub f{my @c=caller;print join(":",@c);}\npackage B;\nA->f();',
];
for(const source of sources)test('M25 stdout and ownership: '+source,()=>{
 const r=compile(source,{maxTstates:300_000_000,inspect(f){assert.deepEqual(checkBankOwnership(f.memory,f.symbols).problems,[]);}});
 assert.equal(r.compileError,0);assert.equal(r.runtimeError,0);assert.equal(r.output,perl(source).replaceAll(':-e:',':case.pl:'));
});
for(const source of ['bless 1,"A";', 'my $o=bless {},[];', 'my $o={};$o->f();', 'A->missing();'])test('M25 rejected operation releases ownership: '+source,()=>{
 const r=compile(source,{inspect(f){assert.deepEqual(checkBankOwnership(f.memory,f.symbols).problems,[]);}});
 assert.equal(r.compileError,0);assert.notEqual(r.runtimeError,0);
});

const more=[
 'sub set{$_[0]="X";print $_[0]}package A;sub f{main::set(scalar caller);print scalar caller;}package B;A::f();',
 'sub A::ENV{print 1}sub B::ENV{print 2}A->ENV();B->ENV();',
 'package A;sub new{bless {},shift}sub read{$_[0]->{x}}sub write{$_[0]->{x}=$_[1];return;}package main;my $o=A->new();$o->write(8);print $o->read();',
 'my $x="abc";my $r=bless \\$x,"S";$x="d";print ref($r),$$r;$r=undef;',
 'package A;sub f{my $n=$_[1];return $n?$_[0]->f($n-1)+1:0;}package main;print A->f(4);',
 'package A;sub f{print scalar caller(0);}package B;sub g{A->f();}package C;B->g();',
 'package A;sub f{print defined scalar caller(-1);}package main;A->f();',
 'package A;sub f{my $n=shift;if($n){f($n-1)}else{print scalar caller(1)}}package B;A::f(2);',
 'package A;sub f{print 1}sub g{print 2}package main;my $m="f";A->$m($m="g");',
];
for(const source of more)test('M25 additional Perl comparison: '+source,()=>{
 const r=compile(source,{maxTstates:300_000_000,inspect(f){assert.deepEqual(checkBankOwnership(f.memory,f.symbols).problems,[]);}});
 assert.equal(r.compileError,0);assert.equal(r.runtimeError,0);assert.equal(r.output,perl(source));
});
for(const source of ['package A;sub ENV{1}package main;A->ENV();','my $c="";$c->f();','my $c=undef;$c->f();','my $m=sub{1};A->$m();','sub f{bless \\$_[0],"A";}f(1);'])test('M25 invalid invocant, CODE method name or readonly referent: '+source,()=>{
 const r=compile(source,{inspect(f){assert.deepEqual(checkBankOwnership(f.memory,f.symbols).problems,[]);}});
 assert.equal(r.compileError,0);assert.notEqual(r.runtimeError,0);
});
test('M25 object stringification preserves class, kind and same referent identity',()=>{
 const source='my $o=bless {},"A";my $b=$o;print $o,"|$b|",$o."!";';
 const r=compile(source,{inspect(f){assert.deepEqual(checkBankOwnership(f.memory,f.symbols).problems,[]);}});
 assert.equal(r.compileError,0);assert.equal(r.runtimeError,0);
 const normalize=x=>x.replaceAll(/0x[0-9a-f]+/g,'IDENTITY');assert.equal(normalize(r.output),normalize(perl(source)));
 assert.match(r.output,/^(A=HASH\(0x[0-9a-f]+\))\|\1\|\1!$/);
});

test('M25 ref uses the existing package name for an alias',()=>{
 const source='package A;package main;my $o=bless {},"main::A";print ref($o);';
 const r=compile(source,{inspect(f){assert.deepEqual(checkBankOwnership(f.memory,f.symbols).problems,[]);}});
 assert.equal(r.compileError,0);assert.equal(r.runtimeError,0);
 assert.equal(perl(source),'A');assert.equal(r.output,perl(source));
});
