import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m42/reference.mjs';

for(const [name,code] of [
 ['grep-parentheses','my $p="a";my @a=("ab","cd","af");print join(":",grep(/$p/,@a));'],
 ['grep-expression','my @a=(1,2,3);print join(":",grep($_>1,@a));'],
 ['map-parentheses','my @a=(1,2,3);print join(":",map($_+1,@a));'],
 ['parenthesized-expression','my @a=(1,2,3);my @b=map ($_+1),@a;print join(":",@b),"/";my @c=grep ($_>1),@a;print join(":",@c);'],
 ['alias','my @a=(1,2,3);my @b=map(++$_,@a);my @c=grep($_>2,@a);$c[0]=8;print join(":",@a),"/",join(":",@b);'],
 ['empty','my @a;print scalar(grep($_,@a)),":",scalar(map($_,@a));'],
 ['existing-expression','my @a=(1,2,3);my @b=map $_+1,@a;my @c=grep $_>1,@a;print join(":",@b),"/",join(":",@c);'],
 ['existing-block','my @a=(1,2,3);print join(":",map {$_+1} @a),"/",join(":",grep {$_>1} @a);'],
])test('M42 list operator call '+name,async()=>{
 const ref=reference('list-call-'+name,code);assert.equal(ref.status,0,ref.stderr);
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:150_000_000});const r=run(x);
 assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
