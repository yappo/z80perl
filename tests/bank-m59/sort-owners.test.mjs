import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {fixture,add,pause,owners,release} from '../bank-b5/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
for(const [name,code] of [
 ['numeric','my@b=(2,3);print sort {$b<=>$a} @b;'],
 ['string','my@v=("b","a");print sort {$a cmp $b} @v;'],
 ['generic','my@v=(2,1);print sort {my$x=$a; $x<=>$b} @v;'],
 ['map-grep','my@a=map{$_+1}(1,2);my@b=grep{$_>1}@a;print sort {$b<=>$a} @b;'],
 ['error-before','sub f($){}f();my@v=sort{$a<=>$b}(2,1);'],
 ['error-after','my@v=sort{$a<=>$b}(2,1);sub f($){}f();'],
])test('M59 sort compiler owners '+name,async()=>{
 const p=reference('m59-sort-'+name,code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:180000000}),r=run(a);
 assert.equal(r.exitCode===0,p.status===0,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
test('M59 sort compiler owners full release',()=>{
 const f=fixture(['my@b=(2,3);print sort{$b<=>$a}@b;'],add+'\nlive: NOP',{pages:256,maxTstates:180000000});
 pause(f);owners(f);release(f);
});
