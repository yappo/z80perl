import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {readU32,checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';

test('M24 restores a saved machine with active local values and dynamically registered CODE',async()=>{
 const input='$x=1;*{"f"}=sub{$x};{local $x=2;print "ready";print f();}print f();';
 const a=await ExecutionSession.create(metadata,imageText,[source(input)]);
 a.start('run');a.machine.advance(100_000_000,m=>Buffer.from(m.stdout).toString()==='ready');
 assert.equal(a.machine.done,false);a.pause();run(a,'boundary');
 const snapshot=await a.save(),b=await ExecutionSession.restore(metadata,imageText,snapshot);
 const first=run(a),second=run(b);assert.equal(first.status,'normal');assert.equal(second.stdout,'ready21');
 assert.equal(second.stdout,first.stdout);assert.equal(second.tstates,first.tstates);
 assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});

test('M24 public example runs through the standard session',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(fs.readFileSync('examples/m24/symbols.pl','utf8'))]);
 const r=run(a);assert.equal(r.status,'normal');assert.equal(r.stdout,'normal:1\ntemporary:2\nreplacement\nnormal:3\n');
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});

test('M24 saved local values cross a physical page during recursive calls',async()=>{
 const input='$a=9;sub f{my $n=shift;local($a,$b,$c,$d,$e,$f,$g,$h)=($n,2,3,4,5,6,7,8);f($n-1) if $n>0;print $a if $n==0;}f(70);print $a;';
 const a=await ExecutionSession.create(metadata,imageText,[source(input)],{maxTstates:1_000_000_000});
 const r=run(a);assert.equal(r.status,'normal');assert.equal(r.stdout,'09');
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
