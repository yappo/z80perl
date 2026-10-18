import test from 'node:test';
import assert from 'node:assert/strict';
import {cases,reference} from '../../tools/m32/reference.mjs';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
for(const [name,code] of cases)test('M32 fixed Perl: '+name,async()=>{
 const ref=reference(name,code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:name.endsWith("page")?300_000_000:100_000_000});const r=run(a);
 assert.equal(r.status,ref.status===0?'normal':'abnormal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.deepEqual([...a.machine.stdout],ref.stdoutBytes);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
for(const [code,pattern] of [
 ['vec("A",0,8)=66;',/unsupported assignment target/],
])test('M32 explicit boundary: '+code,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)]);const r=run(a);assert.equal(r.status,'abnormal');assert.match(r.stderr,pattern);assert.equal(r.stdout,'');assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
test('M32 public byte example matches Perl',async()=>{
 const {readFileSync}=await import('node:fs');const code=readFileSync('examples/m32/bytes.pl','utf8'),ref=reference('public-example',code);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:100_000_000});const r=run(a);assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});

test('M39 converts substr writeback into a vec numeric value',async()=>{
 const code='my $s="A";substr(vec($s,0,8),1,1)="6";print $s;',ref=reference('numeric-substr-vec',code);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)]),r=run(a);
 assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
