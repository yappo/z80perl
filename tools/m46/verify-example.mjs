// Offline preparation and comparison only. Execution uses the shared Z80 machine.
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import assert from 'node:assert/strict';
import {spawnSync} from 'node:child_process';
import {inspectMedia} from '../m45/media.mjs';
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'z80perl-m46-example-'));
try{
 const ref=spawnSync(path.resolve('build/m0/reference/perl-5.44.0/perl'),[path.resolve('examples/m46/files.pl')],{cwd:dir});
 assert.equal(ref.status,0,String(ref.stderr));
 assert.deepEqual(fs.readFileSync('build/m46/example-cli.stdout'),ref.stdout);
 assert.deepEqual(fs.readFileSync('build/m46/example-cli.stderr'),ref.stderr);
 const file=inspectMedia(fs.readFileSync('build/m46/example-output.bin')).files.find(f=>f.name==='bytes.dat');
 assert.deepEqual(Buffer.from(file.bytes),fs.readFileSync(path.join(dir,'bytes.dat')));
 const result=JSON.parse(fs.readFileSync('build/m46/example-cli.json'));
 assert.equal(result.status,'normal');
 assert.deepEqual(fs.readFileSync('build/bank/runtime/image.json'),fs.readFileSync('build/web/image.json'));
 console.log(JSON.stringify({image:result.build.imageSha256,abi:result.build.abi,tstates:result.tstates,phases:result.phases,stdout:result.stdout,stderr:result.stderr,fileHex:Buffer.from(file.bytes).toString('hex')},null,2));
}finally{fs.rmSync(dir,{recursive:true,force:true});}
