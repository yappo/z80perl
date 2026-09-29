import fs from 'node:fs';
import {createHash} from 'node:crypto';
import {expandAssembly} from './link-runtime.mjs';
const destination=process.argv[2]??'docs/development/results/bank-b2';
if(fs.existsSync(destination))throw Error('Refusing to overwrite evidence');
const result=JSON.parse(fs.readFileSync('build/bank/b2-comparison.json'));
if(result.failures||result.cases!==875)throw Error('B2 comparisons have not all passed');
const image=JSON.parse(fs.readFileSync('build/bank/runtime/image.json'));
const files=[...new Set(expandAssembly('runtime/m20.asm').map(r=>r.file)),
  'runtime/bank/gateway.inc','tools/bank/link-runtime.mjs','tools/bank/run.mjs','tools/bank/compare-b2.mjs',
  'tools/shared/memory-controller.mjs','tools/shared/perl-computer.mjs','tools/shared/bank-image.mjs',
  'tests/bank/link-runtime.test.mjs','tools/bank/record-b2.mjs','tools/m20/generate_tables.py','grammar/perly-m20.y',
  'tools/m1/assemble.mjs','tools/bank/build.mjs','tools/bank/index.mjs','package.json','package-lock.json','reference-perl.json'];
const sha=bytes=>createHash('sha256').update(bytes).digest('hex');
const ratio=result.results.map(r=>r.bankTstates/r.flatTstates).sort((a,b)=>a-b);
const measurement={phase:'B2',abi:image.abi,comparisons:result.cases,failures:0,
  placements:image.placements,residentFreeBytes:8192-image.placements[0].bytes,
  tstateRatio:{min:ratio[0],median:ratio[Math.floor(ratio.length/2)],max:ratio.at(-1)},
  maxStackBytes:Math.max(...result.results.map(r=>r.cpuStack)),
  sourceSha256:Object.fromEntries(files.map(f=>[f,sha(fs.readFileSync(f))])),
  pages:image.pages.map(p=>({id:p.id,sha256:sha(Uint8Array.from(p.bytes))}))};
const logs=[['bank-tests.log','/tmp/bank-b2-tests.log'],['language-tests.log','/tmp/bank-b2-flat-tests.log']].map(([name,source])=>{
  const text=fs.readFileSync(source,'utf8').replaceAll(process.cwd(),'<repository>');
  if(!/ℹ fail 0\b/.test(text))throw Error('Missing successful test log: '+source);
  return {name,text};
});
fs.mkdirSync(destination,{recursive:true});
fs.writeFileSync(destination+'/measurements.json',JSON.stringify(measurement,null,2)+'\n');
fs.copyFileSync('build/bank/b2-comparison.json',destination+'/comparison.json');
fs.copyFileSync('build/bank/runtime/image.json',destination+'/image.json');
for(const {name,text} of logs)fs.writeFileSync(destination+'/'+name,text);
console.log(measurement);
