import test from 'node:test';
import assert from 'node:assert/strict';
import {cases,reference} from '../../tools/m33/reference.mjs';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
for(const [name,code] of cases)test('M33 fixed Perl: '+name,async()=>{
 const ref=reference(name,code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:name.endsWith("page")?300_000_000:name==="stash-fetch-sub"?150_000_000:100_000_000});const r=run(a);
 assert.equal(r.status,ref.status===0?'normal':'abnormal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.deepEqual([...a.machine.stdout],ref.stdoutBytes);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
