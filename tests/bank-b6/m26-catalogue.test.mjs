import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {spawnSync} from 'node:child_process';
import {ExecutionSession,imageText,metadata,source,run,mutateSnapshot} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const inputs=()=>[source('print 7;'),{...source('unparsed @@@@@', 'lib/A.pm'),kind:'module'}];
test('CLI and browser register sources before running code and retain the original module bytes',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,inputs());const result=run(a);
 assert.equal(result.status,'normal');assert.equal(result.stdout,'7');assert.equal(result.modules.entries[0].name,'lib/A.pm');
 assert.equal(result.modules.entries[0].length,14);assert.equal(result.input.associations.length,1);
 assert.equal(result.input.sources[0].kind,'module');assert.equal(result.input.sources[1].kind,'run');
 assert.deepEqual(checkBankOwnership(a.memory,a.image.kernel.symbols,{machineRoots:true}).problems,[]);
 const {ExecutionSession:BrowserSession}=await import('../../build/web/session.mjs');
 const b=await BrowserSession.create(metadata,imageText,inputs());assert.deepEqual(run(b),result);
 fs.mkdirSync('build/m26',{recursive:true});
 const path='build/m26/catalogue-cli-input.pm',report='build/m26/catalogue-cli-report.json';fs.writeFileSync(path,'unparsed @@@@@');
 const cli=spawnSync(process.execPath,['tools/bank/cli.mjs','-e','print 7;','--module','lib/A.pm='+path,'--report',report],{encoding:'utf8',timeout:120000});
 assert.equal(cli.status,0,cli.stderr);assert.equal(cli.stdout,'7');assert.deepEqual(JSON.parse(fs.readFileSync(report)),result);
});
test('snapshot restores source roles and the Z80 catalogue without registering twice',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,inputs());run(a,'compile');run(a,'boundary');
 const saved=await a.save(),b=await ExecutionSession.restore(metadata,imageText,saved);
 assert.equal(b.inputs[0].kind,'module');assert.deepEqual(b.observe().modules,a.observe().modules);
 assert.deepEqual(run(b),run(a));
 const altered=await mutateSnapshot(saved,p=>p.sources[0].kind='run');
 await assert.rejects(ExecutionSession.restore(metadata,imageText,altered),/input differs/);
});
test('session rejects unknown source roles before creating a CPU',async()=>{
 await assert.rejects(ExecutionSession.create(metadata,imageText,[{...source('1;'),kind:'other'}]),/Unknown source kind/);
});
