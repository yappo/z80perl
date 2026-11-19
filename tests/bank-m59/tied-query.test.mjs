import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const cases=[
 ['scalar','my$x;print defined(tied($x))?1:0; $x=7;print defined(tied $x)?1:0,":",$x;'],
 ['reference','my$x={a=>7};print defined(tied($x))?1:0,":",$x->{a};'],
 ['array','my@a=(1,2);print defined(tied(@a))?1:0,":",join ":",@a;'],
 ['hash','my%h=(a=>3);print defined(tied(%h))?1:0,":",$h{a};'],
 ['scalar-deref','my$x=5;my$r=\\$x;print defined(tied($$r))?1:0,":",$x;'],
 ['elements','my@a=(3);my%h=(a=>4);print defined(tied($a[0]))?1:0,defined(tied($h{a}))?1:0,":",$a[0],$h{a};'],
 ['missing','my@a;my%h;print defined(tied($a[3]))?1:0,defined(tied($h{x}))?1:0,":",scalar(@a),":",exists($h{x})?1:0;'],
 ['glob','print defined(tied(*STDOUT))?1:0;'],
 ['method','package A;sub x{my($self,$fh)=@_;return eval {tied($fh)->can("TIEHANDLE")}||0}package main;print A->x(7);'],
 ['target-identity','package A;sub TIEHASH{bless {},$_[0]}package main;my%h;tie %h,"A";my$r=\\%h;print ref(tied(%$r)),":",defined(tied($r))?1:0;'],
];
for(const[name,code]of cases)test('M59 tied query '+name,async()=>{
 const p=reference('m59-tied-query-'+name,code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:170000000}),r=run(a);
 assert.equal(r.exitCode,p.status,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
