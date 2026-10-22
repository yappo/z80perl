import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m40/reference.mjs';
const strict=fs.readFileSync('build/m0/reference/perl-5.44.0/lib/strict.pm','utf8');
const cases=[
 ['hash-declarations','my (%a,%b);print scalar keys %a,":",scalar keys %b;'],
 ['read-write','BEGIN {print $^H,":"; $^H=1024; print $^H,":"} print $^H;'],
 ['scope','BEGIN {$^H=0x10200;} {BEGIN {print $^H,":";$^H|=2;print $^H,":"}} BEGIN {print $^H;}'],
 ['reference','BEGIN {my $r=\\$^H; $$r=123456; print $^H,":",$$r;}'],
 ['runtime','print $^H,":";$^H=131074;print $^H;'],
 ['import-original','use strict; BEGIN {print $^H;}'],
 ['unimport-original','use strict; no strict "refs"; BEGIN {print $^H;}'],
];
for(const [name,code]of cases)test('M40 hints '+name,async()=>{
 const modules={'lib/strict.pm':strict};const ref=reference('m40-'+name,code,modules);assert.equal(ref.status,0,ref.stderr);
 const x=await ExecutionSession.create(metadata,imageText,[source(code),{...source(strict,'lib/strict.pm'),kind:'module'}],{maxTstates:300_000_000});
 // Register the unmodified pragma as a module, not as a top-level program.
 const r=run(x);assert.equal(r.status,'normal',JSON.stringify({err:r.stderr,exit:r.exitCode,t:r.tstates}));
 assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
