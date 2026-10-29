import fs from 'node:fs';import path from 'node:path';import assert from 'node:assert/strict';import {spawnSync} from 'node:child_process';
import {ExecutionSession,imageText,metadata,source,run,s} from '../../tests/bank-b6/fixture.mjs';
import {checkBankOwnership} from '../shared/bank-inspect.mjs';
const code=fs.readFileSync('examples/m51/unicode.pl'),module=fs.readFileSync('examples/m51/lib/utf8.pm');
assert.deepEqual(module,fs.readFileSync('build/m0/reference/perl-5.44.0/lib/utf8.pm'));
const p=spawnSync(path.resolve('build/m0/reference/perl-5.44.0/perl'),['-I'+path.resolve('build/m0/reference/perl-5.44.0/lib'),'examples/m51/unicode.pl']);assert.equal(p.status,0,p.stderr.toString());
const a=await ExecutionSession.create(metadata,imageText,[source(code,'unicode.pl'),{...source(module,'lib/utf8.pm'),kind:'module'}],{maxTstates:600000000});const r=run(a);assert.equal(r.exitCode,0,r.stderr);assert.deepEqual(Buffer.from(a.machine.stdout),p.stdout);assert.deepEqual(Buffer.from(a.machine.stderr),p.stderr);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
console.log(JSON.stringify({image:metadata.imageSha256,tstates:r.tstates,stdout:r.stdout,stderr:r.stderr,exitCode:r.exitCode},null,2));
