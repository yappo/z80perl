import fs from 'node:fs';
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
import {sourceSnapshot,git} from '../m7/snapshot.mjs';
const dir=process.argv[2]??'build/m28/record';
assert(!fs.existsSync(dir),'Do not replace previous evidence');
assert.equal(git('-C','z80emuweb','status','--porcelain'),'');
const imageText=fs.readFileSync('build/bank/runtime/image.json'),image=JSON.parse(imageText);
const report={source:sourceSnapshot(),abi:image.abi,imageSha256:createHash('sha256').update(imageText).digest('hex'),romPages:image.pages.length,residentBytes:image.placements[0].bytes,
 parser:JSON.parse(fs.readFileSync('build/bank/parser/parser-report.json')),dependencyClean:true,
 comparisons:[],note:'Comparison files retain their exact source alongside the fixed Perl run. Raw observations and logs stay under ignored build/m28.'};
for(const name of fs.readdirSync('build/m28/reference')){
 const root='build/m28/reference/'+name,file=root+'/comparison.json';if(!fs.existsSync(file))continue;
 const result=JSON.parse(fs.readFileSync(file)),source=fs.readFileSync(root+'/case.pl');
 assert.equal(result.imageSha256,report.imageSha256,'Comparison must use the recorded image: '+name);
 assert.equal(result.status,'normal');assert.equal(result.stdout,result.reference.stdout);assert.equal(result.stderr,result.reference.stderr);
 report.comparisons.push({name,sourceSha256:createHash('sha256').update(source).digest('hex'),...result});
}
fs.mkdirSync(dir,{recursive:true});fs.writeFileSync(dir+'/summary.json',JSON.stringify(report,null,2)+'\n');
console.log(JSON.stringify({abi:report.abi,imageSha256:report.imageSha256,romPages:report.romPages,comparisons:report.comparisons.length}));
