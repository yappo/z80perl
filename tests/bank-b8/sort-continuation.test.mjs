import test from 'node:test';
import assert from 'node:assert/strict';
import {compile} from '../bank-compiler/compile-fixture.mjs';
import {perl} from '../bank-runtime/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
// Include the exact order and direction of callback operands, not only the
// final permutation. This detects differences hidden by a pure comparison.
for(const n of [0,1,2,3,7,16,17,18,31,32,33,65])for(const shape of ['ascending','descending','mixed','duplicates']){
 const a=Array.from({length:n},(_,i)=>shape==='ascending'?i:shape==='descending'?n-i:shape==='mixed'?(i*43+11)%n:i%3);
 const source=`my @x=(${a.join(',')});my @r=sort {print "$a:$b,";return $a<=>$b} @x;print q{|},join q{:},@r;`;
 test(`Perl comparator trace ${shape}/${n}`,()=>{
  const r=compile(source,{maxTstates:800_000_000,inspect(f){assert.deepEqual(checkBankOwnership(f.memory,f.symbols).problems,[]);}});
  assert.equal(r.compileError,0);assert.equal(r.runtimeError,0);assert.equal(r.output,perl(source));
 });
}
const cases=[
 ['nested generic sort','my @x=(3,1,2);print sort {my @r=sort {return $b<=>$a} (5,4,6);print @r;return $a<=>$b} @x;'],
 ['nested function','sub compare {print "$a:$b,";return $a<=>$b} my @x=(3,1,4,2);print sort {compare()} @x;'],
 ['stable aliases','my @x=(2,1,2,1,2,1);my $i=0;foreach(sort {return $a<=>$b} @x){$_=++$i}print join q{:},@x;'],
 ['empty comparison','my @x=(3,2,1);print sort {return} @x;'],
 ['reverse string','my @x=(q{b},q{a},q{},q{b},q{abc});print join q{:},sort {print "$a:$b,";return $b cmp $a} @x;'],
 ['mutated values','my @x=(3,1,4,2);print sort {$a+=0;$b+=0;print "$a:$b,";return $a<=>$b} @x;'],
];
for(const [name,source] of cases)test('resumable sort: '+name,()=>{
 const r=compile(source,{maxTstates:500_000_000,inspect(f){assert.deepEqual(checkBankOwnership(f.memory,f.symbols).problems,[]);}});
 assert.equal(r.compileError,0);assert.equal(r.runtimeError,0);assert.equal(r.output,perl(source));
});
