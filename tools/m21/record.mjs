// M21 accepts the current ABI20 interpreter without duplicating its implementation.
import fs from 'node:fs';
import assert from 'node:assert/strict';
import {execFileSync} from 'node:child_process';
import {hash} from '../m7/snapshot.mjs';
import {snapshot} from './snapshot.mjs';
const out='build/m21';fs.mkdirSync(out,{recursive:true});
const before=snapshot();
function node(args){return execFileSync(process.execPath,args,{encoding:'utf8',maxBuffer:32*1024*1024,env:{...process.env,NO_COLOR:'1'}});}
execFileSync('python3',['tools/m21/fetch-reference.py'],{stdio:'inherit'});
process.stdout.write(node(['tools/m20/record.mjs']));
const tap=node(['--test','--test-reporter=tap','tests/m21/integration.test.mjs']);
fs.writeFileSync(out+'/integration.tap',tap);
const count=key=>{const m=[...tap.matchAll(new RegExp('^# '+key+' (\\d+)$','gm'))];assert.equal(m.length,1);return +m[0][1];};
for(const key of ['fail','skipped','cancelled','todo'])assert.equal(count(key),0);
assert.equal(count('pass'),count('tests'));
process.stdout.write(node(['tools/m21/cpan-audit.mjs']));
const current=JSON.parse(fs.readFileSync('build/m20/summary.json'));
const integrated=JSON.parse(fs.readFileSync(out+'/integration.json'));
const cpan=JSON.parse(fs.readFileSync(out+'/cpan-audit.json'));
const summary={stage:'M21 acceptance',runtime:'M20 ABI20',binarySha256:current.binarySha256,versions:current.versions,
 suites:[...current.suites,{name:'M21 integration',tests:count('tests'),passed:count('pass')}],total:current.total+count('tests'),passed:current.passed+count('pass'),
 referenceComparisons:{regression:current.referenceComparisons,integration:integrated.comparisons.length,isolatedCpanFeatures:cpan.probes.filter(p=>p.matches).length},
 referenceKnownDifferences:current.referenceKnownDifferences,cpan:{nativeModuleCases:cpan.moduleCases.length,isolatedFeatureProbes:cpan.probes.length,originalRunsOnZ80:false,sha256:cpan.sha256},source:snapshot()};
assert.equal(summary.source.fingerprint,before.fingerprint,'Inputs changed during acceptance');
fs.writeFileSync(out+'/summary.json',JSON.stringify(summary,null,2)+'\n');
if(process.argv.includes('--save')){
 const dest='docs/development/results/m21';fs.mkdirSync(dest,{recursive:true});
 const names=['summary.json','integration.tap','integration.json','cpan-audit.json'];
 for(const name of names)fs.copyFileSync(out+'/'+name,dest+'/'+name);
 // Current regression evidence, not a rewrite of the M20 historical record.
 for(const name of ['summary.json','tests.tap','memory-map.json','build-report.json','parser-report.json','demo-result.json']){
  const target='current-'+name;fs.copyFileSync('build/m20/'+name,dest+'/'+target);names.push(target);
 }
 fs.writeFileSync(dest+'/manifest.json',JSON.stringify({command:'npm run record:m21',files:Object.fromEntries(names.map(n=>[n,hash(dest+'/'+n)]))},null,2)+'\n');
}
console.log(`M21: ${summary.passed}/${summary.total}; comparisons ${JSON.stringify(summary.referenceComparisons)}; known differences ${summary.referenceKnownDifferences}`);
