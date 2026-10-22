import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m40/reference.mjs';
const cases=[
 ['scalar','package P;our $x=7;sub import { *main::x=\\$P::x; } package main;BEGIN {P->import();$^H|=1024;} print $x;'],
 ['array','package P;our @x=(7);sub import { *main::x=\\@P::x; } package main;BEGIN {P->import();$^H|=1024;} print $x[0];'],
 ['hash','package P;our %x=(a=>7);sub import { *main::x=\\%P::x; } package main;BEGIN {P->import();$^H|=1024;} print $x{a};'],
 ['glob','package P;our $x=7;sub import { *main::x=*P::x; } package main;BEGIN {P->import();$^H|=1024;} print $x;'],
 ['same-package','BEGIN {*x=\\$P::x;$^H|=1024;}print $x;'],
 ['other-target','package P;our $x=7;sub import {*Q::x=\\$P::x;} package Q;BEGIN {P->import();$^H|=1024;}print $x;'],
];
for(const [name,code]of cases)test('M40 imported variable '+name,async()=>{
 const ref=reference('import-'+name,code);
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:180_000_000});const r=run(x);
 assert.equal(r.status,ref.status?'abnormal':'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
