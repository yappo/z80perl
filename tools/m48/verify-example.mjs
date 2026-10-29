// Media preparation and native comparison are offline. The Z80 loads and
// compiles the module files and performs every file operation at runtime.
import fs from 'node:fs';import path from 'node:path';import os from 'node:os';import assert from 'node:assert/strict';import {spawnSync} from 'node:child_process';
import {formatMedia,inspectMedia} from '../m45/media.mjs';import {exampleFiles} from './example-files.mjs';
const root=path.resolve('build/m48'),dir=fs.mkdtempSync(path.join(os.tmpdir(),'z80perl-m48-example-'));fs.mkdirSync(root,{recursive:true});
try{
 const files=exampleFiles();for(const f of files){fs.mkdirSync(path.dirname(path.join(dir,f.name)),{recursive:true});fs.writeFileSync(path.join(dir,f.name),f.bytes);}
 fs.writeFileSync(root+'/example-input.bin',formatMedia(files,{bytes:32768}));
 const cli=spawnSync(process.execPath,['tools/bank/cli.mjs','--storage',root+'/example-input.bin','--storage-out',root+'/example-output.bin','--report',root+'/example-cli.json','examples/m48/file-modules.pl']);
 fs.writeFileSync(root+'/example-cli.stdout',cli.stdout);fs.writeFileSync(root+'/example-cli.stderr',cli.stderr);assert.equal(cli.status,0,String(cli.stderr));
 const ref=spawnSync(path.resolve('build/m0/reference/perl-5.44.0/perl'),['-Ilib',path.resolve('examples/m48/file-modules.pl')],{cwd:dir});assert.equal(ref.status,0,String(ref.stderr));assert.deepEqual(cli.stdout,ref.stdout);assert.deepEqual(cli.stderr,ref.stderr);
 const output=inspectMedia(fs.readFileSync(root+'/example-output.bin')).files.find(f=>f.name==='result.txt');assert.deepEqual(Buffer.from(output.bytes),fs.readFileSync(path.join(dir,'result.txt')));
 const r=JSON.parse(fs.readFileSync(root+'/example-cli.json'));console.log(JSON.stringify({image:r.build.imageSha256,abi:r.build.abi,tstates:r.tstates,phases:r.phases,stdout:r.stdout,stderr:r.stderr,fileText:Buffer.from(output.bytes).toString()},null,2));
}finally{fs.rmSync(dir,{recursive:true,force:true});}
