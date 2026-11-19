import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
for (const form of ['sleep(0,0)', 'sleep((0,0))']) test('M59 sleep rejects multiple arguments '+form, async()=>{
 const code='print "bad";'+form+';', p=reference('m59-sleep-many',code);
 assert.notEqual(p.status,0);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:100000000}), r=run(a);
 assert.equal(r.exitCode,29);assert.equal(r.stdout,'');assert.match(r.stderr,/Z80 syntax error/);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
