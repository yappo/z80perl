import fs from 'node:fs';
import {createHash} from 'node:crypto';
import {execFileSync} from 'node:child_process';
export const hash=file=>createHash('sha256').update(fs.readFileSync(file)).digest('hex');
export const git=(...args)=>execFileSync('git',args,{encoding:'utf8'}).trim();
// All executable inputs, fixtures, lockfiles and tool sources; never generated build output.
export function sourceSnapshot(){
 const files=['package.json','package-lock.json','reference-perl.json','.gitmodules'];
 function walk(dir){for(const entry of fs.readdirSync(dir,{withFileTypes:true})){
  const p=dir+'/'+entry.name;
  if(entry.name==='__pycache__')continue;
  if(entry.isDirectory())walk(p);else if(entry.isFile())files.push(p);
  else throw Error('Unexpected input type: '+p);
 }}
 for(const dir of ['runtime','grammar','tools','tests','examples','web'])walk(dir);
 const entries=Object.fromEntries(files.sort().map(f=>[f,hash(f)]));
 const submodule=git('-C','z80emuweb','rev-parse','HEAD');
 const fingerprint=createHash('sha256').update(JSON.stringify({files:entries,submodule})).digest('hex');
 return {baseCommit:git('rev-parse','HEAD'),submodule,fingerprint,files:entries,
  note:'Fingerprint identifies exact executable inputs including any uncommitted M7 files; baseCommit alone does not identify them.'};
}
