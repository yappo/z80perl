import test from 'node:test';
import assert from 'node:assert/strict';
import {compile} from '../bank-compiler/compile-fixture.mjs';
import {perl} from '../bank-runtime/fixture.mjs';
import {checkBankOwnership,readU32} from '../../tools/shared/bank-inspect.mjs';
for(const source of [
 'my $x=1;my @y=($x+2,$x+3,$x+4);print @y;',
 'sub capture{return \\$_[0]}my $x=1;my $r=capture($x+2);print $$r;$x+=1;print $x+3,$$r;',
 'sub f{$_[0]+2}my $x=f(1);my $y=f(2);print $x,$y,f(3);',
 'sub f{my $n=$_[0];if($n){return $n+f($n-1)}return 0;}print f(6);',
 'my $n=0;while($n<8){print $n+1;$n++;}',
 'my $x=32767;print $x+1,$x*2,$x-1;',
 'sub capture{return \\$_[0]}my $x=2;my $r=capture($x+1);$$r="kept";print $x+4,$$r;',
])test('reused integer temporary preserves escaping values: '+source,()=>{
 const r=compile(source,{maxTstates:500_000_000,inspect(f){
  const view=checkBankOwnership(f.memory,f.symbols);assert.deepEqual(view.problems,[]);
  for(const {state} of view.contexts){const id=readU32(state,f.symbols.X32_IV_TEMP-0xc000);if(id)assert.ok(view.all.get('V32').has(id));}
 }});assert.equal(r.compileError,0);assert.equal(r.runtimeError,0);
 if(source.includes('32767'))assert.equal(r.output,'-32768-232766');else assert.equal(r.output,perl(source));
});
