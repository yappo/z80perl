import test from 'node:test';
import assert from 'node:assert/strict';
import {compile} from '../bank-compiler/compile-fixture.mjs';
import {perl,set} from '../bank-runtime/fixture.mjs';
import {inspectBankRecords,readU32,checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const sources=[
 'my $x=1;{my $x=3;print $x;}print $x;',
 'my $i=0;my $a;my $b;while($i<2){my $x=$i++;if($i==1){$a=sub{$x++};}else{$b=sub{$x++};}}print $a->(),$b->(),$a->(),$b->();',
 'my $x=7;sub outer{my $n=$_[0];my $f=sub{$x+$n};$f->()}print outer(2),outer(3);',
 'sub f{my $n=$_[0];if($n){f($n-1)}print $n;}f(4);',
 'my $x=1;sub f{$_[0]++;}f($x);print $x;',
 'my $x="abcd";sub f{$_[0]="XYZ";}f(substr($x,1,2));print $x;',
 'my @a=(1,2);my %h=(a=>3);push @a,4;print @a,$h{a};',
 'print defined $unknown;$unknown=9;print $unknown;',
 '{my $x=0;sub f{$x++;} }print f(),f(),f();',
];
for(const source of sources)test('compiled pad positions preserve lexical identity: '+source,()=>{
 const r=compile(source,{before:set('B32_NAMESPACE+4',0x80010000),maxTstates:300_000_000,inspect(f){
  const v=checkBankOwnership(f.memory,f.symbols);assert.deepEqual(v.problems,[]);
  for(const [space,offset] of [['U32',48],['FN32',44]])for(const {bytes} of v.all.get(space).values()){
   const layout=v.vector(readU32(bytes,offset));assert.equal(new Set(layout.map(row=>readU32(row))).size,layout.length);
   assert.ok(layout.length<32);for(const row of layout)assert.ok(readU32(row)>=0x80010000);
  }
 }});assert.equal(r.compileError,0);assert.equal(r.runtimeError,0);assert.equal(r.output,perl(source));
});
test('root OP operands use dense positions, independent of the full binding ID',()=>{
 const r=compile('my $a=2;my $b=3;print $a,$b,$a;', {before:set('B32_NAMESPACE+4',0x12340000),inspect(f,{unit,nodes}){
  const v=inspectBankRecords(f.memory,f.symbols),keys=v.vector(readU32(unit,48)).map(row=>readU32(row));assert.equal(keys.length,2);
  for(const node of nodes.filter(n=>[3,5,56].includes(n.kind))){const slot=readU32(node.bytes,24);assert.ok(slot>=1&&slot<=2);assert.equal(keys[slot-1],readU32(node.bytes,16));}
 }});assert.equal(r.output,'232');
});
