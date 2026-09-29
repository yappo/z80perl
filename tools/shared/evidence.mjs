import fs from 'node:fs';
import path from 'node:path';
import {createHash,randomBytes} from 'node:crypto';

// Validate before running measurements. Historical evidence is never a default
// output, and even an empty existing directory is not eligible for replacement.
export function evidenceDestination(args,label){
 const i=args.indexOf('--output');
 if(i>=0&&(!args[i+1]||args[i+1].startsWith('--')))throw Error('--output requires a directory');
 if(!args.includes('--save')&&i<0)return null;
 const stamp=new Date().toISOString().replaceAll(':','-');
 const dest=i>=0?args[i+1]:`docs/development/results/records/${stamp}-${label}-${randomBytes(3).toString('hex')}`;
 if(fs.existsSync(dest))throw Error(`Evidence destination already exists: ${dest}`);
 return dest;
}
export function publishEvidence(dest,files,metadata={}){
 if(!dest)return;
 for(const [name,file]of Object.entries(files)){
  if(path.basename(name)!==name||name==='manifest.json')throw Error('Invalid evidence filename: '+name);
  if(!fs.statSync(file).isFile())throw Error('Evidence input is not a file: '+file);
 }
 fs.mkdirSync(path.dirname(dest),{recursive:true});
 fs.mkdirSync(dest); // Exclusive ownership: concurrent runs cannot replace it.
 const hashes={};
 for(const [name,file]of Object.entries(files)){
  const target=path.join(dest,name);
  fs.copyFileSync(file,target,fs.constants.COPYFILE_EXCL);
  hashes[name]=createHash('sha256').update(fs.readFileSync(target)).digest('hex');
 }
 fs.writeFileSync(path.join(dest,'manifest.json'),JSON.stringify({...metadata,recordedAt:new Date().toISOString(),files:hashes},null,2)+'\n',{flag:'wx'});
 console.log('Saved evidence: '+dest);
}
