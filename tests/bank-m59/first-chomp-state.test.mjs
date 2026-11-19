import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from '../bank-b6/fixture.mjs';
import {fixture,add,pause,owners,release} from '../bank-b5/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const first='sub f {my@a=(1,2,3);print List::Util::first(sub {$_[0]++;$_==2},@a),":",$_[0]}my$n=7;f($n);';
const chomp='my@a=("one\\n","two\\n");print chomp(@a),":",join(",",@a);';
for(const[name,code]of [['first',first],['first-exception','eval {List::Util::first(sub {die "x\\n"},1)};'],['chomp',chomp]])test('M59 first/chomp full release '+name,()=>{
 const f=fixture([code],add+'\nlive: NOP',{pages:256,maxTstates:250000000});pause(f);owners(f);release(f);
});
function at(m,label){const q=m.cpu.getState(),ad=s[label];return !q.queueDepth&&q.registers.pc===ad&&m.memory.locate(ad).page===image.kernel.symbolPages[label]+(ad>=8192?(ad>>>12)-2:0);}
for(const[name,code,label]of [['first',first,'CALLBACK59_CALL_CODE'],['chomp',chomp,'CHOMP59_WRITE']])test('M59 first/chomp snapshot '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:250000000});a.machine.advanceObserved(200000000,m=>at(m,label));assert(at(a.machine,label));a.pause();
 const b=await ExecutionSession.restore(metadata,imageText,await a.save()),r=run(a),q=run(b);
 assert.equal(r.exitCode,0,r.stderr);assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);assert.equal(q.tstates,r.tstates);
 assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
