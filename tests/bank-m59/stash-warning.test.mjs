import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
for(const[name,body]of [
 ['root','my$pack="absent::";print exists($::{$pack})?1:0;'],
 ['package','my$key="absent";print exists($Some::{$key})?1:0;'],
 ['ordinary-warning','print $Some::value // "empty";'],
 ['carp-fetch','package Carp;sub _fetch_sub{my($pack,$sub)=@_;$pack.="::";return unless exists($::{$pack});for($::{$pack}){return unless ref \\$_ eq "GLOB" && *$_{HASH} && exists $$_{$sub};for($$_{$sub}){return ref \\$_ eq "GLOB" ? *$_{CODE}:undef}}}BEGIN{print defined(_fetch_sub utf8=>"is_utf8")?1:0;}'],
])test('M59 once warning and stash '+name,async()=>{
 const code='BEGIN{${^WARNING_BITS}="U"x21;}'+body,p=reference('m59-stash-'+name,code);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:170000000}),r=run(a);
 assert.equal(r.stdout,p.stdout,r.stderr);assert.equal(r.stderr,p.stderr);assert.equal(r.exitCode===0,p.status===0);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
