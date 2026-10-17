import test from 'node:test';
import assert from 'node:assert/strict';
import {reference} from '../../tools/m35/reference.mjs';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {cases} from '../../tools/m35/anonymous-reference.mjs';

for(const [name,code] of cases)test('M35 anonymous CV '+name,async()=>{
 const ref=reference('anonymous-'+name,code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:150_000_000});const r=run(a);
 assert.equal(r.status,ref.status===0?'normal':'abnormal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
