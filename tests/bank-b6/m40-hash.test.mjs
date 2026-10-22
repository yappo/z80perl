import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m40/reference.mjs';
const cases=[
 ['set','BEGIN {$^H{x}=7;print $^H{x},":",$^H;} print scalar keys %^H;'],
 ['scope','BEGIN {$^H{x}=7;} {BEGIN {$^H{x}=8;print $^H{x},":";}} BEGIN {print $^H{x};}'],
 ['delete','BEGIN {$^H{x}=7;delete $^H{x};print exists $^H{x}?1:0;}'],
 ['replace','BEGIN {%^H=(a=>1,b=>2);print $^H{a},":",$^H{b};%^H=();print scalar keys %^H;}'],
 ['ref','BEGIN {$^H{x}=7;my $r=\\$^H{x};$$r=8;print $^H{x};}'],
 ['runtime','%^H=(x=>3);print $^H{x},":",$^H;'],
];
for(const [name,code]of cases)test('M40 hint hash '+name,async()=>{
 const ref=reference('m40-hash-'+name,code);assert.equal(ref.status,0,ref.stderr);
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:150_000_000});const r=run(x);
 assert.equal(r.status,'normal',JSON.stringify({err:r.stderr,exit:r.exitCode,t:r.tstates}));assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
