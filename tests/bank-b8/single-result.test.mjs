import test from 'node:test';
import assert from 'node:assert/strict';
import {compile} from '../bank-compiler/compile-fixture.mjs';
import {perl} from '../bank-runtime/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const sources=[
 'sub f{1}my @r=f();print scalar @r,@r;',
 'sub f{return undef}foreach(f()){$_=7;print $_;}',
 'sub f{$_[0]}my $x=1;my @a=f($x);$x=2;print @a;',
 'sub f{@_}my @r=f(1,2,3);print @r;',
 'sub g{return 2,3}sub f{g();42}my @r=f();print scalar @r,@r;',
 'sub g{42}sub f{g();return 2,3}my @r=f();print scalar @r,@r;',
 'sub f{if($_[0]){return 7}return 2,3}print f(1),f(0);',
 'sub f{my $x=4;return sub{++$x}}my @r=f();print $r[0]->(),$r[0]->();',
 'sub f{return}sub g{1;f()}my @r=g();print scalar @r;',
 'sub f{my $x=3;return $x}foreach(f()){$_++;print $_;}print f();',
 'sub f{$_[0]++;if($_[0]<3){f($_[0]);}$_[0]}my $x=0;print f($x);',
];
for(const source of sources)test('one-value return snapshot: '+source,()=>{
 const r=compile(source,{maxTstates:150_000_000,inspect(f){assert.deepEqual(checkBankOwnership(f.memory,f.symbols).problems,[]);}});
 assert.equal(r.compileError,0);assert.equal(r.runtimeError,0);assert.equal(r.output,perl(source));
});
