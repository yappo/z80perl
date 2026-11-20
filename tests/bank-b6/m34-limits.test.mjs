import test from 'node:test';
import assert from 'node:assert/strict';
import {reference} from '../../tools/m39/reference.mjs';
import {ExecutionSession,imageText,metadata,source,run,s,image} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
for(const value of ['"1.2"','"v1.2.3"','"32768"','-1','"123456"'])test('M39 resolves the former M34 VERSION boundary '+value,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source('package A;our $VERSION='+value+';package main;A->VERSION;')]);const r=run(a);
 const ref=reference('former-version-boundary','package A;our $VERSION='+value+';package main;A->VERSION;');assert.equal(r.status,ref.status===0?'normal':'abnormal');assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
for(const [name,code] of [
 ['spelling','package A;our $VERSION=" \t1.20_3\n";print "[",A->VERSION,"][",A->VERSION(1),"][",$VERSION,"]";'],
 ['string-undef','package A;our $VERSION=" undef";print A->VERSION;'],
 ['empty','package A;our $VERSION="";A->VERSION;'],
 ['invalid-undef','package A;our $VERSION="undef ";A->VERSION;'],
 ['version-object','package A;our $VERSION=version->new(" 1.20 ");my $v=A->VERSION;print ref($v),":",$v,":",ref($VERSION);'],
])test('M34 VERSION return '+name,async()=>{
 const ref=reference('version-result-'+name,code);
 const session=await ExecutionSession.create(metadata,imageText,[source(code)]);
 const result=run(session);
 assert.equal(result.status,ref.status===0?'normal':'abnormal',result.stderr);
 assert.equal(result.stdout,ref.stdout);
 assert.equal(result.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(session.memory,s,{machineRoots:true}).problems,[]);
});
test('M34 resumes inside an active inheritance walk',async()=>{
 const code='package A;sub f{7}package B;our @ISA=("A");package main;print B->f();';
 const a=await ExecutionSession.create(metadata,imageText,[source(code)]);a.start();
 const pc=s.MRO34_WALK,page=image.kernel.symbolPages.MRO34_WALK+((pc>>>12)-2);
 a.machine.advance(100_000_000,m=>m.phase===3&&!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===pc&&m.memory.locate(pc).page===page);
 assert.equal(a.machine.done,false);assert.equal(a.machine.cpu.getState().registers.pc,pc);a.pause();run(a,'boundary');
 const b=await ExecutionSession.restore(metadata,imageText,await a.save());const r=run(a),q=run(b);
 assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,'7');assert.equal(q.tstates,r.tstates);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());
 assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
 assert(r.values.some(v=>v.nativeMethod==='UNIVERSAL::isa'));
});
