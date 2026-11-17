import test from 'node:test';import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from '../bank-b6/fixture.mjs';
import {checkBankOwnership,readU32} from '../../tools/shared/bank-inspect.mjs';
import {fixture,add,pause,owners,release} from '../bank-b5/fixture.mjs';
function at(m,label){const c=m.cpu.getState(),ad=s[label];return !c.queueDepth&&c.registers.pc===ad&&m.memory.locate(ad).page===image.kernel.symbolPages[label]+(ad>=8192?(ad>>>12)-2:0);}
const code='my$r=[];my$w=$r;builtin::weaken($w);print builtin::is_weak($w)?1:0;$r=undef;print defined($w)?1:0;';
for(const label of ['REFERENCE57_LINK_HEAD','WEAK57_DROP_COMPARE'])test('M57 weak reference snapshot '+label,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000});
 a.machine.advanceObserved(150000000,m=>at(m,label));assert(at(a.machine,label),label);a.pause();
 const b=await ExecutionSession.restore(metadata,imageText,await a.save()),r=run(a),q=run(b);
 assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,'10');assert.equal(q.tstates,r.tstates);assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);
 assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
for(const[name,text]of[
 ['live','my$r=[];our$w=$r;builtin::weaken($w);'],
 ['weak-cycle','our$r={};$r->{self}=$r;builtin::weaken($r->{self});'],
 ['destroy','our$x=[];our$w;package A;sub DESTROY{$main::w=$main::x;builtin::weaken($main::w)}package main;my$r=bless {},"A";$r=undef;$x=undef;print defined($w)?1:0;'],
 ['cache-class','package A;sub DESTROY{print "D";}package main;my$s="12.5";my$r=bless \\$s,"A";print $s+1,":",ref($r),":";my$t=$s;print $t+1,":",ref(\\$t),":";'],
])test('M57 releases all owners '+name,()=>{
 const f=fixture([text],add+'\nlive:\nNOP',{pages:256,maxTstates:300000000});pause(f);owners(f);release(f);assert.equal(readU32(f.memory.peekCpu(s.WR57_HEAD,4)),0);
 if(name==='destroy')assert.equal(Buffer.from(f.machine.stdout).toString(),'0');
 if(name==='cache-class')assert.equal(Buffer.from(f.machine.stdout).toString(),'13.5:A:13.5:SCALAR:D');
});
test('M57 static bootstrap publishes real native CVs',async()=>{
 const text='List::Util::bootstrap("List::Util","1.70");my$s=\\%builtin::;for(qw(blessed refaddr reftype weaken unweaken is_weak)){print defined($s->{$_})?1:0;}my$r=[];my$w=$r;Scalar::Util::weaken($w);print Scalar::Util::isweak($w)?1:0;$r=undef;print defined($w)?1:0;';
 const a=await ExecutionSession.create(metadata,imageText,[source(text)],{maxTstates:200000000}),r=run(a);assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,'11111110');assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
