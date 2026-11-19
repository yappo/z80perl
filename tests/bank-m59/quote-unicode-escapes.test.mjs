import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const prefix='BEGIN{$^H|=8388608;}';
for(const[name,code]of [
 ['double',prefix+'my$x="\\😀";print length($x),":",ord($x);'],
 ['single',prefix+"my$x='\\😀';print length($x),':',ord(substr($x,1));"],
 ['repeated',prefix+'my$x="'+('\\😀'.repeat(200))+'";print length($x);'],
 ['substitution',prefix+'my$x="a";$x=~s/a/\\😀/;print length($x),":",ord($x);'],
 ['pattern',prefix+'my$x="😀";print $x=~/^\\😀$/?1:0;'],
 ['runtime-pattern','my$x=chr(0x200b).chr(0x1f600);print $x=~/^\\Q$x\\E$/?1:0;'],
])test('M59 escaped Unicode source '+name,async()=>{
 const p=reference('m59-unicode-escape-'+name,code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000}),r=run(a);
 assert.equal(r.exitCode,p.status,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
