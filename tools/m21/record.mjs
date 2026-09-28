// Accept the current interpreter without duplicating its implementation.
import fs from 'node:fs';
import assert from 'node:assert/strict';
import {execFileSync} from 'node:child_process';
import {hash} from '../m7/snapshot.mjs';
import {snapshot} from './snapshot.mjs';
import {evidenceDestination,publishEvidence} from '../shared/evidence.mjs';
const destination=evidenceDestination(process.argv.slice(2),'acceptance');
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
const summary={stage:'M21 acceptance',runtime:'ABI '+JSON.parse(fs.readFileSync('build/web/runtime.json')).symbols.ABI_VERSION,binarySha256:current.binarySha256,versions:current.versions,
 suites:[...current.suites,{name:'M21 integration',tests:count('tests'),passed:count('pass')}],total:current.total+count('tests'),passed:current.passed+count('pass'),
 referenceComparisons:{regression:current.referenceComparisons,integration:integrated.comparisons.length,isolatedCpanFeatures:cpan.probes.filter(p=>p.matches).length},
 referenceKnownDifferences:current.referenceKnownDifferences,cpan:{nativeModuleCases:cpan.moduleCases.length,isolatedFeatureProbes:cpan.probes.length,originalRunsOnZ80:false,sha256:cpan.sha256},source:snapshot()};
assert.equal(summary.source.fingerprint,before.fingerprint,'Inputs changed during acceptance');
fs.writeFileSync(out+'/summary.json',JSON.stringify(summary,null,2)+'\n');
if(destination){
 const names=['summary.json','integration.tap','integration.json','cpan-audit.json'];
 const files=Object.fromEntries(names.map(name=>[name,out+'/'+name]));
 for(const name of ['summary.json','tests.tap','memory-map.json','build-report.json','parser-report.json','demo-result.json'])files['current-'+name]='build/m20/'+name;
 publishEvidence(destination,files,{command:'node tools/m21/record.mjs --save',source:summary.source});
}
console.log(`M21: ${summary.passed}/${summary.total}; comparisons ${JSON.stringify(summary.referenceComparisons)}; known differences ${summary.referenceKnownDifferences}`);
