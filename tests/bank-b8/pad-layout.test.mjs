import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {createBankMachine} from '../../tools/bank/run.mjs';
import {perl} from '../bank-runtime/fixture.mjs';
import {readU32,checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';

const image=JSON.parse(fs.readFileSync(process.env.BANK_IMAGE_PATH??'build/bank/runtime/image.json'));
const symbols=image.kernel.symbols;
function checkPad(source,firstId,inspect) {
  let seeded=false,inspected=false;
  const machine=createBankMachine(image,source,{name:'case.pl',maxTstates:300_000_000,traceLimit:0,observePhase({phase}){
    if(phase===1 && !seeded){
      // Seed only the next ID. The Z80 parser allocates the actual bindings.
      for(let byte=0;byte<4;byte++) machine.memory.write(symbols.B32_NAMESPACE+4+byte,(firstId>>>(byte*8))&255);
      seeded=true;
    }
    if(phase===2 && !inspected){
      const view=checkBankOwnership(machine.memory,symbols,{machineRoots:true});
      assert.deepEqual(view.problems,[]);
      const unit=view.get('U32',readU32(machine.memory.peekCpu(symbols.M32_UNIT,4)));
      inspect(view,unit);
      inspected=true;
    }
  }});
  machine.run();
  assert.equal(machine.fault,null);assert.equal(machine.termination,'normal');
  assert.ok(seeded && inspected);assert.equal(machine.exitCode,0);
  assert.deepEqual(machine.stderr,[]);assert.equal(Buffer.from(machine.stdout).toString(),perl(source));
  assert.deepEqual(checkBankOwnership(machine.memory,symbols,{machineRoots:true}).problems,[]);
}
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
 checkPad(source,0x80010000,view=>{
  for(const [space,offset] of [['U32',48],['FN32',44]])for(const {bytes} of view.all.get(space).values()){
   const layout=view.vector(readU32(bytes,offset));
   assert.equal(new Set(layout.map(row=>readU32(row))).size,layout.length);
   assert.ok(layout.length<32);
   for(const row of layout)assert.ok(readU32(row)>=0x80010000);
  }
 });
});
test('root OP operands use dense positions, independent of the full binding ID',()=>{
 checkPad('my $a=2;my $b=3;print $a,$b,$a;',0x12340000,(view,unit)=>{
  const keys=view.vector(readU32(unit,48)).map(row=>readU32(row));
  assert.equal(keys.length,2);assert.ok(keys.every(id=>id>=0x12340000));
  let checked=0;
  const seen=new Set();
  for(let id=readU32(unit,32);id;){
   assert.ok(!seen.has(id));seen.add(id);
   const node=view.get('O32',id);
   if([3,5,56].includes(node[0]|node[1]<<8)){
    const slot=readU32(node,24);
    assert.ok(slot>=1&&slot<=2);assert.equal(keys[slot-1],readU32(node,16));checked++;
   }
   id=readU32(node,4);
  }
  assert.ok(checked>0);
 });
});
