import test from 'node:test';
import assert from 'node:assert/strict';
import {compile} from '../bank-compiler/compile-fixture.mjs';
import {perl} from '../bank-runtime/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';

const sources=[
 'sub f{print scalar @_,defined $_[0];}f();f(7);f();',
 'sub f{print scalar @_;push @_,7;print @_;}f();f();',
 'sub f{$_[2]=4;print scalar @_,defined $_[0],$_[2];}f();f();',
 'sub f{return \\@_;}my $a=f();my $b=f();push @$a,8;print @$a,scalar @$b;',
 'my $n=0;sub f{push @_,++$n;if($n<3){f()}print @_;}f();',
 'sub f{print scalar @_;return sub{$_[0]};}my $c=f();print $c->(9);',
 'sub f{$_[0]++;}my $x=4;f($x);f();print $x;',
];
for(const source of sources)test('empty calls materialize independent argument arrays only when needed: '+source,()=>{
 const result=compile(source,{maxTstates:300_000_000,inspect(f){
  assert.deepEqual(checkBankOwnership(f.memory,f.symbols).problems,[]);
 }});
 assert.equal(result.compileError,0);assert.equal(result.runtimeError,0);assert.equal(result.output,perl(source));
});
