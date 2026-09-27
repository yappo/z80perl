import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import {spawnSync} from 'node:child_process';
const root=path.resolve('build/m0/reference/perl-5.44.0');
const env={...Object.fromEntries(Object.entries(process.env).filter(([k])=>!k.startsWith('PERL'))),LANG:'C',LC_ALL:'C'};
assert.equal(spawnSync(root+'/perl',['-I'+root+'/lib','-e','print $^V'],{env}).stdout.toString(),'v5.44.0');
export function reference(source,{module=false}={}){
 const dir=fs.mkdtempSync(path.resolve('build/m21/perl-'));
 try{
  fs.writeFileSync(dir+'/case.pl',source);
  const r=spawnSync(root+'/perl',['-I'+root+'/lib',...(module?['-I'+path.resolve('build/m21/reference')]:[]),'case.pl'],{cwd:dir,env,timeout:5000});
  assert.equal(r.signal,null);assert.ifError(r.error);
  return {status:r.status,stdout:r.stdout.toString(),stderr:r.stderr.toString().split(path.resolve('build/m21/reference')).join('<module-root>')};
 }finally{fs.rmSync(dir,{recursive:true,force:true});}
}
