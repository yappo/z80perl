import fs from 'node:fs';
import path from 'node:path';
import {createHash} from 'node:crypto';
import {execFileSync} from 'node:child_process';
import {assembleFile} from '../../../build/m20/tools.mjs';
import {snapshot} from '../../../tools/m21/snapshot.mjs';
const root='docs/reviews/z80perl-2026-09-27';
const hash=f=>createHash('sha256').update(fs.readFileSync(f)).digest('hex');
const walk=d=>fs.readdirSync(d,{withFileTypes:true}).flatMap(e=>e.isDirectory()?walk(d+'/'+e.name):[d+'/'+e.name]);
const docs=walk('docs/development').filter(f=>f.endsWith('.md')).concat(fs.readdirSync('docs').filter(f=>f.endsWith('.md')).map(f=>'docs/'+f));
const image=assembleFile('runtime/m20.asm');
const manifests=[];
for(const f of walk('docs/development/results').filter(f=>path.basename(f)==='manifest.json')){
 const d=JSON.parse(fs.readFileSync(f)); const entries=Object.entries(d.files??{}).filter(([k,v])=>typeof v==='string'&&/^[a-f0-9]{64}$/.test(v));
 manifests.push({path:f,checked:entries.length,issues:entries.flatMap(([name,h])=>{const target=path.join(path.dirname(f),name); return !fs.existsSync(target)?[{name,kind:'missing'}]:hash(target)!==h?[{name,kind:'hash-mismatch'}]:[];})});
}
const special=image.listing.filter(x=>/^(LDIR|LDDR|OUT|IN|DI|EI|HALT|EXX)\b/.test(x.source));
const report={commit:execFileSync('git',['rev-parse','HEAD'],{encoding:'utf8'}).trim(),submodule:execFileSync('git',['-C','z80emuweb','rev-parse','HEAD'],{encoding:'utf8'}).trim(),executableSnapshot:snapshot(),binarySha256:createHash('sha256').update(image.binary).digest('hex'),documents:docs.sort().map(p=>({path:p,lines:fs.readFileSync(p,'utf8').split('\n').length-1,sha256:hash(p)})),manifests,specialInstructions:special};
fs.writeFileSync(root+'/inspection.json',JSON.stringify(report,null,2)+'\n');
console.log(JSON.stringify({documents:docs.length,development:docs.filter(x=>x.startsWith('docs/development/')).length,manifests:manifests.length,artifacts:manifests.reduce((s,x)=>s+x.checked,0),manifestIssues:manifests.filter(x=>x.issues.length),binarySha256:report.binarySha256,fingerprint:report.executableSnapshot.fingerprint,specialCounts:Object.fromEntries([...new Set(special.map(x=>x.source.split(' ')[0]))].map(n=>[n,special.filter(x=>x.source.split(' ')[0]===n).length]))}));
