import fs from 'node:fs';
import path from 'node:path';
import {createHash} from 'node:crypto';
const root='build/m0/reference/perl-5.44.0/lib';
const files=['strict.pm','warnings.pm','Carp.pm','Exporter.pm','Exporter/Heavy.pm'];
const result={reference:JSON.parse(fs.readFileSync('reference-perl.json')),files:files.map(file=>{
 const text=fs.readFileSync(path.join(root,file),'utf8');let pod=false;
 return {file,sha256:createHash('sha256').update(text).digest('hex'),lines:text.split('\n').flatMap((text,i)=>{
  if(/^=cut\b/.test(text))pod=false;else if(/^=\w/.test(text))pod=true;
  return /=~|!~|\b(?:qr|split|pos)\b|\bs[^a-zA-Z_0-9\s]|\b(?:tr|y)[^a-zA-Z_0-9\s]|@\w+/.test(text)?[{line:i+1,pod,text}]:[];
 })};
})};
fs.mkdirSync('build/m37',{recursive:true});fs.writeFileSync('build/m37/inventory.json',JSON.stringify(result,null,2)+'\n');
console.log(result.files.map(f=>`${f.file}: ${f.lines.length} candidate lines`).join('\n'));
