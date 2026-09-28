import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import {evidenceDestination,publishEvidence} from '../../tools/shared/evidence.mjs';
test('evidence records are exclusive and manifest is written only after success',()=>{
 const dir=fs.mkdtempSync(path.join(os.tmpdir(),'z80perl-evidence-'));
 try{
  fs.writeFileSync(dir+'/input.txt','proof');
  const dest=evidenceDestination(['--output',dir+'/result'],'test');
  publishEvidence(dest,{'proof.txt':dir+'/input.txt'},{command:'test'});
  const manifest=fs.readFileSync(dest+'/manifest.json');
  assert.throws(()=>evidenceDestination(['--output',dest],'test'),/already exists/);
  assert.throws(()=>publishEvidence(dest,{'proof.txt':dir+'/input.txt'}),/EEXIST/);
  assert.deepEqual(fs.readFileSync(dest+'/manifest.json'),manifest);
  assert.throws(()=>publishEvidence(dir+'/failed',{'missing.txt':dir+'/missing'}),/ENOENT/);
  assert.equal(fs.existsSync(dir+'/failed/manifest.json'),false);
  assert.throws(()=>evidenceDestination(['--output'],'test'),/requires a directory/);
  assert.equal(evidenceDestination([],'test'),null);
 }finally{fs.rmSync(dir,{recursive:true,force:true});}
});
