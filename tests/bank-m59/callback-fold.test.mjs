import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {formatMedia} from '../../tools/m45/media.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
for(const[name,body]of [
 ['success','my$i=ord(8);print $i;1;'],
 ['exception','my$i=ord(8);die "broken\\n";'],
 ['multiple','my$i=ord(8);my$j=length("abcd");print $i,":",$j;1;'],
 ['loop','my$i=ord(8);foreach my$c(7,6,5,4,3,2,1){$i<<=8;$i|=ord($c)}print unpack("H*",pack("Q",$i));1;'],
 ])test('M59 folding during FETCH require '+name,async()=>{
 const code='package A;sub TIEHASH{bless {},$_[0]}sub FETCH{require Broken;1}package main;my%h;tie %h,"A";eval{print $h{x}};print $@;';
 const modules={'lib/Broken.pm':body},p=reference('m59-callback-fold-'+name,code,modules);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{storageBytes:formatMedia([{name:'lib/Broken.pm',bytes:Buffer.from(body)}]),maxTstates:200000000});const r=run(a);
 assert.equal(r.stdout,p.stdout,r.stderr);assert.equal(r.stderr,p.stderr);assert.equal(r.exitCode===0,p.status===0);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});

test('M59 callback folding snapshot retains the correct stack page',async()=>{
 const code='package A;sub TIEHASH{bless {},$_[0]}sub FETCH{require Broken;1}package main;my%h;tie %h,"A";print $h{x};';
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{storageBytes:formatMedia([{name:'lib/Broken.pm',bytes:Buffer.from('my$i=ord(8);print $i;1;')}]),maxTstates:200000000});
 const label='FOLD32_VALUE_READY',address=s[label];
 const at=m=>{const q=m.cpu.getState();return !q.queueDepth&&q.registers.pc===address&&m.memory.locate(address).page===image.kernel.symbolPages[label]+(address>>>12)-2;};
 a.machine.advanceObserved(150000000,at);assert(at(a.machine));a.pause();
 const b=await ExecutionSession.restore(metadata,imageText,await a.save()),r=run(a),q=run(b);
 assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,'561');assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);assert.equal(q.tstates,r.tstates);
 assert.deepEqual(a.memory.snapshot(),b.memory.snapshot());assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
