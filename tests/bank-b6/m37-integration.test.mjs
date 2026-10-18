import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {spawnSync} from 'node:child_process';
import {ExecutionSession,imageText,metadata,source,run,s,image} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {loadBankImage} from '../../tools/shared/bank-image.mjs';
import {reference} from '../../tools/m37/reference.mjs';
test('M37 public program agrees through CLI, browser session and pinned Perl',async()=>{
 const code=fs.readFileSync('examples/m37/string-matching.pl','utf8'),ref=reference('public-integration',code);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)]),r=run(a);
 assert.equal(ref.status,0,ref.stderr);assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 const {ExecutionSession:WebSession}=await import('../../build/web/session.mjs');
 const b=await WebSession.create(metadata,imageText,[source(code)]);assert.deepEqual(run(b),r);
 const report='build/m37/public-cli.json';
 const cli=spawnSync(process.execPath,['tools/bank/cli.mjs','-e',code,'--report',report],{encoding:'utf8',timeout:180000});
 assert.equal(cli.status,0,cli.stderr);assert.equal(cli.stdout,ref.stdout);assert.equal(cli.stderr,ref.stderr);assert.deepEqual(JSON.parse(fs.readFileSync(report)),r);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
for(const code of [fs.readFileSync('examples/m37/string-matching.pl','utf8'),'$_="abc";s//X/;tr///;print split;', 'my @a=("X","Y");my $s="a";$s =~ s/a/@a/;'])test('M37 gives every generated OP a source location: '+code.slice(0,30),async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)]);const r=run(a,'op');assert.equal(r.status,'paused',r.stderr);
 for(const op of r.ops)assert.ok(op.line>0,JSON.stringify(op));
 const done=run(a);assert.equal(done.status,'normal',done.stderr);
});
test('M37 validates installed ROM capacity against image and boot descriptor',()=>{
 const max=Math.max(...image.pages.map(p=>p.id));assert.ok(max>=0x8040);
 const memory=loadBankImage(image);assert.equal(memory.profile.ranges.find(r=>r.kind==='rom').count,image.romPages);
 for(const amount of [undefined,64,image.romPages+1]){
  const changed={...image,romPages:amount};assert.throws(()=>loadBankImage(changed),/ROM|placement|profile/);
 }
 assert.equal(image.romPages,max-0x8000+1);
});
