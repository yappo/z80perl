import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {createBankMachine} from '../../tools/bank/run.mjs';
import {checkBankOwnership,readU32} from '../../tools/shared/bank-inspect.mjs';
const image=JSON.parse(fs.readFileSync(process.env.BANK_IMAGE_PATH??'build/bank/runtime/image.json')),symbols=image.kernel.symbols;
const sources=[
 'my $x=1; print ++$x; print $x+3;',
 'my @a=(1,2);my $r=\\@a;push @$r,3;print @a;',
 'my $r={a=>[1,2]};$r->{a}->[0]++;print $r->{a}->[0];',
 'sub f{$_[0]++}my $x=1;f($x);print $x;',
 'sub f{my $n=shift;return $n?f($n-1)+1:0}print f(3);',
 'sub f{my $n=1;return sub{++$n}}my $c=f();print $c->(),$c->();',
 'sub f{$_[0]="X"}my $s="abc";f(substr($s,1,1));print $s;',
 'my @a=(1,2);for my $n(@a){$n++;}print @a;',
 'my @a=map {my $n=$_;sub{$n}} (1,2);print $a[0]->();',
 'my @a=grep {$_>1} (1,2,3);print @a;',
 'my @a=sort {$b<=>$a} (1,3,2);print @a;',
 'my $r;{my $x=1;$r=\\$x;}print $$r;',
];
for(const source of sources)test('every completed source OP has balanced owners: '+source,()=>{
 const m=createBankMachine(image,source,{name:'case.pl',traceLimit:0});let checks=0,last=-1;
 const boundary=m=>{const s=m.cpu.getState();return m.phase===3&&!s.queueDepth&&s.registers.pc===symbols.RUN32_NEXT&&m.memory.mapping[2]===image.kernel.symbolPages.RUN32_NEXT&&s.tstates!==last;};
 while(!m.done){m.advance(m.options.maxTstates,boundary);if(m.done)break;last=m.cpu.getState().tstates;
  const mapping=m.memory.mapping,input=m.input.position;
  const result=checkBankOwnership(m.memory,symbols,{unitRoots:[readU32(m.memory.peekCpu(symbols.M32_UNIT,4))]});
  assert.deepEqual(result.problems,[],`after ${checks} OPs, t=${last}`);assert.deepEqual(m.memory.mapping,mapping);assert.equal(m.input.position,input);checks++;
 }
 assert.equal(m.exitCode,0,m.fault);assert.ok(checks>0);
});
