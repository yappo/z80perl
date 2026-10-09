import test from 'node:test';
import assert from 'node:assert/strict';
import {compile} from './compile-fixture.mjs';
import {perl} from '../bank-runtime/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
export const sources=[
 'my $r=(*{"f"}=sub{1});$r=sub{2};print f(),ref($r);',
 'sub f(){1}*{"f"}=sub{2};print f(),(\\&f)->();',

 '*{"f"}=sub{7};print f();',
 'my $p="A";my $n="f";*{$p."::".$n}=sub{8};print A::f();',
 'package A;*{"f"}=sub{3};print f();package main;print A::f();',
 '*{"main::f"}=sub{4};print f();',
 '*{"::f"}=sub{5};print f();',
 'sub f{1}my $old=\\&f;*{"f"}=sub{2};print $old->(),f();',
 '$f=1;@f=(2,3);%f=(a=>4);*{"f"}=sub{5};print $f,@f,$f{a},f();',
 'my $n=1;*{"f"}=sub{++$n};print f(),f(),$n;',
 'my $r=(*{"A::f"}=sub{7});print "$r:",ref($r),":",A::f(),":",ref(\\$r);',
 'my $r=(*{"f"}=sub{7});print $r;',
 'my $name=substr("abcdef",2,2);*{$name}=sub{8};print cd();',
 'package A;*{"main::B::f"}=sub{__PACKAGE__};print B::f();',
 '*{"f"}=sub{1};my $r=\\&f;*{"f"}=sub{2};print $r->(),f();',
 'sub install{my $n=shift;my $v=shift;*{$n}=sub{$v}}install("f",3);install("g",4);print f(),g();',
];
for(const source of sources)test('M24 CODE registration stdout matches Perl: '+source,()=>{
 const r=compile(source,{maxTstates:300_000_000,inspect(f){assert.deepEqual(checkBankOwnership(f.memory,f.symbols).problems,[]);}});
 assert.equal(r.compileError,0);assert.equal(r.runtimeError,0);assert.equal(r.output,perl(source));
});

for(const source of ['*{"f"}=1;', '*{"f"}=undef;', 'my $x=1;*{"f"}=\\$x;', '*{""}=sub{1};'])test('M24 rejects unsupported glob installation and releases temporary owners: '+source,()=>{
 const r=compile(source,{inspect(f){assert.deepEqual(checkBankOwnership(f.memory,f.symbols).problems,[]);}});
 assert.equal(r.compileError,0);assert.notEqual(r.runtimeError,0);
});
test('M24 rejects glob list assignment until its result and alias rules are implemented',()=>assert.notEqual(compile('(*{"f"})=(sub{1});').compileError,0));
