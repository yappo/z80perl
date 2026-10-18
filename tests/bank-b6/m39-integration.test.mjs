import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {spawnSync} from 'node:child_process';
import {ExecutionSession,imageText,metadata,source,run,s,image} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {loadBankImage} from '../../tools/shared/bank-image.mjs';
import {reference} from '../../tools/m39/reference.mjs';
test('M39 public program agrees through CLI, browser session and pinned Perl',async()=>{
 const code=fs.readFileSync('examples/m39/numbers-versions.pl','utf8'),ref=reference('public-integration',code);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)]),r=run(a);
 assert.equal(ref.status,0,ref.stderr);assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 const {ExecutionSession:WebSession}=await import('../../build/web/session.mjs');
 const b=await WebSession.create(metadata,imageText,[source(code)]);assert.deepEqual(run(b),r);
 const report='build/m39/public-cli.json';
 const cli=spawnSync(process.execPath,['tools/bank/cli.mjs','-e',code,'--report',report],{encoding:'utf8',timeout:180000});
 assert.equal(cli.status,0,cli.stderr);assert.equal(cli.stdout,ref.stdout);assert.equal(cli.stderr,ref.stderr);assert.deepEqual(JSON.parse(fs.readFileSync(report)),r);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
