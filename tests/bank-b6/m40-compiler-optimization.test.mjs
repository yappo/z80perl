import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m40/reference.mjs';

const cases=[
 ['shadow-initializer','my $x=4;{my $x=do {my $y=2;$x+$y;};print $x;}print $x;'],
 ['pending-anonymous','my $x=7;my ($a,$b)=(sub {my $x=3;return $x;},$x);print $a->(),$b,$x;'],
 ['pending-named-begin','my $x=7;my ($a,$b)=(do {sub inner {my $y=3;$y;}BEGIN {my $z=2;print $z;}inner();},$x);print $a,$b,$x;'],
 ['my-our-scopes','our $x=9;{my $x=2;our $y=$x;{my $y=4;print $y;}print $y;}print $x;'],
 ['mixed-declarations','my $x=7;my ($x,@a,%h)=($x,3,4);print $x,join(":",@a),scalar keys %h;'],
 ['fresh-eval','my $x=7;print eval q{my ($a,$b)=(sub {my $x=3;$x;},$x);$a->()+$b;};print eval q{my $y=$x+2;$y;};'],
 ['shared-location-hints','sub f {my @c=caller(0);return $c[10]->{x};}BEGIN {$^H{x}="first";}print f(),":",f(),":",f(),";";BEGIN {$^H{x}="second";}print f(),":",f();'],
];
for(const [name,code] of cases)test('M40 compiler optimization '+name,async()=>{
 const ref=reference('optimization-'+name,code);assert.equal(ref.status,0,ref.stderr);
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:180_000_000});const r=run(x);
 assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});

test('M40 compiler restores pending outer declarations across an anonymous function',async()=>{
 const code='my $x=7;my ($a,$b)=(sub {my $x=3;return $x;},$x);print $a->(),$b,$x;',label='SYMBOL32_INTRODUCE_KEEP';
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:180_000_000});a.start();
 a.machine.advance(180_000_000,m=>{const c=m.cpu.getState();return !c.queueDepth&&c.registers.pc===s[label]&&m.memory.locate(s[label]).page===image.kernel.symbolPages[label]+((s[label]>>>12)-2);});
 assert.equal(a.machine.done,false,'a pending outer declaration must survive introduction in the nested function');a.pause();
 const b=await ExecutionSession.restore(metadata,imageText,await a.save());const r=run(a),q=run(b),ref=reference('optimization-pending-snapshot',code);
 assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.equal(q.tstates,r.tstates);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());
 assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
