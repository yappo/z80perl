import test from 'node:test';
import assert from 'node:assert/strict';
import {reference,cases} from '../../tools/m30/reference.mjs';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
for(const [name,code,modules={}] of cases)test('M30 fixed Perl: '+name,async()=>{
 const ref=reference(name,code,modules);
 const a=await ExecutionSession.create(metadata,imageText,[source(code),...Object.entries(modules).map(([name,code])=>({...source(code,name),kind:'module'}))],{maxTstates:100_000_000});
 const r=run(a);assert.equal(r.status,ref.status===0?'normal':'abnormal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
for(const [name,code,prefix] of [
 ['hook','$SIG{__WARN__}=sub{print "ready";print $_[0]};warn "x\n";print "end";','ready'],
 ['nested-local','$SIG{__WARN__}=sub{print "A"};{local $SIG{__WARN__}=sub{print "ready"};warn "x\n"}warn "y\n";','ready'],
 ['propagate','package E;sub PROPAGATE{print "ready";return "new\n"}package main;eval{$@=bless {},"E";die};print $@;','ready'],
])test('M30 snapshot resumes '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)]);a.start();
 a.machine.advance(30_000_000,m=>Buffer.from(m.stdout).toString()===prefix);assert.equal(a.machine.done,false);a.pause();run(a,'boundary');
 const b=await ExecutionSession.restore(metadata,imageText,await a.save());
 const r=run(a),q=run(b);assert.equal(q.status,'normal',q.stderr);assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);assert.equal(q.tstates,r.tstates);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
test('M30 snapshot resumes a loader rethrow hook',async()=>{
 const code='$n=0;$SIG{__DIE__}=sub{$n++;print "ready" if $n==2};eval{require A};print $@;';
 const inputs=[source(code),{...source('die "bad\\n";','lib/A.pm'),kind:'module'}];
 const a=await ExecutionSession.create(metadata,imageText,inputs);a.start();
 a.machine.advance(30_000_000,m=>Buffer.from(m.stdout).toString()==='ready');assert.equal(a.machine.done,false);a.pause();run(a,'boundary');
 const b=await ExecutionSession.restore(metadata,imageText,await a.save());const r=run(a),q=run(b);
 assert.equal(q.status,'normal',q.stderr);assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);assert.equal(q.tstates,r.tstates);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
