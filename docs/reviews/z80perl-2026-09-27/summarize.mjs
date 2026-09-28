import fs from 'node:fs';
const dir='docs/reviews/z80perl-2026-09-27';
const sets=['probes','focused-probes','boundary-probes'].map(n=>({file:n+'.json',...JSON.parse(fs.readFileSync(dir+'/'+n+'.json'))}));
function classification(x){
 if(x.match)return 'observed-match';
 if(/alias deletion/.test(x.name))return 'reference-perl-panic';
 if(x.name.startsWith('constant chain'))return 'F05-constant-capacity';
 if(/flat list|hash 40/.test(x.name))return 'F06-mark-capacity';
 if(x.name==='chained comparison')return 'documented-unsupported-comparison-chain';
 if(x.name==='regex name ambiguity')return 'F04a-unsupported-regex-accepted-as-call';
 if(x.name.includes('substr argument')||x.name.startsWith('lvalue substr'))return 'F04b-unsupported-substr-lvalue';
 if(x.name==='redefined prototype mismatch')return 'F03-prototype-warning';
 if(x.name.startsWith('const sub argument')||x.name==='constant sub reference 1<2')return 'F02-constant-sub-boolean-attributes';
 if(/boolean|readonly argument|wantarray readonly/.test(x.name))return 'F01-runtime-boolean-readonly';
 throw Error('Unclassified: '+x.name);
}
const counts={};const probes=sets.flatMap(s=>s.results.map(x=>{let c=classification(x);counts[c]=(counts[c]??0)+1;return {set:s.file,name:x.name,classification:c};}));
const log=fs.readFileSync(dir+'/regression.log','utf8');
if(!/397 passed \(397\)/.test(log)||!/tests 1516/.test(log)||!/pass 1516/.test(log)||!/fail 0/.test(log))throw Error('Unexpected regression result');
const inspect=JSON.parse(fs.readFileSync(dir+'/inspection.json'));
const result={reviewCommit:inspect.commit,regression:{command:'npm test',exitCode:0,dependencyTests:397,interpreterAndIntegrationTests:1516,total:1913,passed:1913,failed:0,note:'Executed in existing working checkout. CPAN audit is not included in this command. The absolute repository path in regression.log is replaced with <repository>.'},extraProbes:{total:probes.length,sets:sets.map(s=>({file:s.file,referenceOptions:s.referenceOptions,total:s.results.length,matches:s.results.filter(x=>x.match).length,nonmatches:s.results.filter(x=>!x.match).length})),counts,classificationIsNotBugCount:true,probes},integrity:{manifests:inspect.manifests.length,artifacts:inspect.manifests.reduce((n,x)=>n+x.checked,0),issues:inspect.manifests.flatMap(x=>x.issues),binarySha256:inspect.binarySha256,executableInputFingerprint:inspect.executableSnapshot.fingerprint,executableInputCount:Object.keys(inspect.executableSnapshot.files).length},notPerformed:['implementation fixes','next phase','push','fresh checkout rebuild after constant folding','browser recheck','hardware or independent Z80 emulator verification','complete CPAN distribution test suite']};
fs.writeFileSync(dir+'/validation.json',JSON.stringify(result,null,2)+'\n');
console.log(JSON.stringify({regression:result.regression,counts,total:probes.length,integrity:result.integrity}));
