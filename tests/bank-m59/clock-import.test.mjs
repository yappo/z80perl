import test from 'node:test';import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
for(const[name,code,out]of[
 ['import','package A;sub import{*main::time=\\&Time::HiRes::time}package main;BEGIN{A->import}print time==1730000000.123?"ok":"bad";','ok'],
 ['import-call','package A;sub import{*main::time=\\&Time::HiRes::time}package main;BEGIN{A->import}print time()==1730000000.123?"ok":"bad";','ok'],
 ['core-bypass','package A;sub import{*main::time=\\&Time::HiRes::time}package main;BEGIN{A->import}print CORE::time;','1730000000'],
 ['local-definition','sub time{42}print time;','1730000000'],
 ['local-assignment','BEGIN{*time=sub{42}}print time;','1730000000'],
 ['import-perl','package A;sub t{42}sub import{*main::time=\\&t}package main;BEGIN{A->import}print time;','42'],
])test('M59 clock import '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:150000000});a.machine.clock.now=()=>1730000000123;const r=run(a);
 assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,out);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
