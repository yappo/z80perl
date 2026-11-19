import fs from 'node:fs';
import path from 'node:path';
import {createHash} from 'node:crypto';
export function originalFiles(){
 const root='build/m0/reference/perl-5.44.0/lib';
 const inventory=JSON.parse(fs.readFileSync('docs/development/results/m59/dependencies.json'));
 const hashes=new Map(inventory.files.map(f=>[f.name,f.sha256]));
 const names=[...new Set([...hashes.keys(),'Config_git.pl'])];
 return names.map(name=>{
  const bytes=fs.readFileSync(path.join(name.startsWith('Config')?'build/m59/target-config/lib':root,name));
  if(!name.startsWith('Config')&&createHash('sha256').update(bytes).digest('hex')!==hashes.get(name))throw Error('Pinned original differs: '+name);
  return {name:'lib/'+name,bytes};
 });
}
