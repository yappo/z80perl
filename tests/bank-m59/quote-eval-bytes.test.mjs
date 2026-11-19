import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
for(const[name,init]of [
 ['all-bytes','my$x=pack("C*",0..255);'],
 ['unicode','my$x=chr(0x100).chr(0x200b).chr(0x1f600)."\\0\\n\\\\";'],
])test('M59 quoted eval preserves '+name,async()=>{
 const code=init+String.raw`my$q=qq["\Q$x\E"];my$y=eval $q;print $x eq $y ? "same" : "different",":",length($y),":",$@;`;
 const p=reference('m59-quote-eval-'+name,code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:250000000}),r=run(a);
 assert.equal(r.exitCode,p.status,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
