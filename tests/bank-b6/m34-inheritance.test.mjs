import test from 'node:test';
import assert from 'node:assert/strict';
import {cases,reference} from '../../tools/m34/reference.mjs';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
for(const [name,code] of cases)test('M34 fixed Perl: '+name,async()=>{
 const ref=reference(name,code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:150_000_000});const r=run(a);
 assert.equal(r.status,ref.status===0?'normal':'abnormal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
