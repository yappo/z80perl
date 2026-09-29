import fs from 'node:fs';
import {createHash} from 'node:crypto';
import {execFileSync} from 'node:child_process';
import {hash,sourceSnapshot} from '../m7/snapshot.mjs';
import {evidenceDestination,publishEvidence} from '../shared/evidence.mjs';
const destination=evidenceDestination(process.argv.slice(2),'runtime');
const out='build/m20',env={...process.env,NO_COLOR:'1'};delete env.FORCE_COLOR;
fs.mkdirSync(out,{recursive:true});
function run(args){
 try{return execFileSync(process.execPath,args,{encoding:'utf8',env,maxBuffer:32*1024*1024});}
 catch(e){process.stdout.write(e.stdout??'');process.stderr.write(e.stderr??'');throw e;}
}
process.stdout.write(run(['tools/m20/build.mjs']));
execFileSync('python3',['tools/m20/reference-probes.py'],{env,maxBuffer:1024*1024});
process.stdout.write(run(['node_modules/vitest/vitest.mjs','run','--config','tools/m1/vitest.config.mjs','--reporter=json','--outputFile='+out+'/dependency-tests.json']));
const dep=JSON.parse(fs.readFileSync(out+'/dependency-tests.json'));
if(!dep.success||dep.numFailedTests||dep.numPendingTests||dep.numTodoTests)throw Error('Dependency tests failed or skipped');
const files=fs.readdirSync('tests/m20').filter(f=>f.endsWith('.test.mjs')).sort().map(f=>'tests/m20/'+f);
const tap=run(['--test','--test-reporter=tap',...files]);fs.writeFileSync(out+'/tests.tap',tap);
const count=key=>{const found=[...tap.matchAll(new RegExp('^# '+key+' (\\d+)$','gm'))];if(found.length!==1)throw Error('Missing TAP total '+key);return +found[0][1];};
if(count('fail')||count('skipped')||count('cancelled')||count('todo')||count('tests')!==count('pass'))throw Error('M20 tests not completely passing');
process.stdout.write(run(['tools/m20/demo.mjs']));
process.stdout.write(run(['tools/web/build.mjs','--m20']));
fs.writeFileSync(out+'/dependency-tests.json',fs.readFileSync(out+'/dependency-tests.json','utf8').split(process.cwd()+'/').join(''));
const source=sourceSnapshot();
// This saved corpus is a current test input, not a binary-compatibility target.
source.files['docs/development/results/m5/loops-observations.json']=hash('docs/development/results/m5/loops-observations.json');
source.fingerprint=createHash('sha256').update(JSON.stringify({files:source.files,submodule:source.submodule})).digest('hex');
source.note='Fingerprint identifies exact executable inputs including uncommitted M20 changes; baseCommit alone does not identify them.';
const summaries=['review-corrections-observations.json','substr-alias-observations.json','constant-folding-observations.json','acceptance.json','diagnostics-observations.json','expressions-observations.json','ownership-observations.json','strings-observations.json','subroutines-observations.json','general-expressions-observations.json','closures-observations.json','arrays-observations.json','arguments-observations.json','loops-observations.json','hashes-observations.json','references-observations.json','list-operators-observations.json','string-builtins-observations.json'];
const referenceComparisons=summaries.reduce((n,file)=>{const data=JSON.parse(fs.readFileSync(out+'/'+file));return n+(Array.isArray(data)?data.filter(x=>x.kind==='Perl 5.44.0 comparison').length:data.comparisons.length);},0);
const referenceKnownDifferences=summaries.reduce((n,file)=>{const data=JSON.parse(fs.readFileSync(out+'/'+file));return n+(Array.isArray(data)?data.filter(x=>x.kind==='Perl 5.44.0 known difference').length:0);},0);
const suites=[{name:'CPU + ASM',tests:dep.numTotalTests,passed:dep.numPassedTests},{name:'M20 current interpreter',tests:count('tests'),passed:count('pass')}];
fs.writeFileSync(out+'/summary.json',JSON.stringify({suites,total:suites.reduce((n,s)=>n+s.tests,0),passed:suites.reduce((n,s)=>n+s.passed,0),referenceComparisons,referenceKnownDifferences,
 versions:{node:process.version,npm:execFileSync('npm',['--version'],{encoding:'utf8'}).trim(),python:execFileSync('python3',['--version'],{encoding:'utf8'}).trim(),bison:execFileSync(process.env.BISON??'bison',['--version'],{encoding:'utf8'}).split('\n')[0],platform:process.platform,arch:process.arch},
 binarySha256:hash(out+'/interpreter.bin'),source},null,2)+'\n');
if(destination){
 const names=['review-corrections-observations.json','substr-alias-observations.json','constant-folding-observations.json','summary.json','acceptance.json','memory-map.json','demo-result.json','dependency-tests.json','tests.tap','reference-probes.json',
  'diagnostics-observations.json','expressions-observations.json','resources-observations.json','session-observations.json','ownership-observations.json','strings-observations.json','subroutines-observations.json','general-expressions-observations.json','closures-observations.json','arrays-observations.json','arguments-observations.json','loops-observations.json','hashes-observations.json','references-observations.json','list-operators-observations.json','string-builtins-observations.json',
  'interpreter.bin','interpreter.lst','interpreter.sym','build-report.json','parser-report.json','parser-tables.bin','parser-tables.inc','parser-readers.inc','parser-actions.inc','parser.output'];
 publishEvidence(destination,Object.fromEntries(names.map(name=>[name,out+'/'+name])),{command:'node tools/m20/record.mjs --save',source});
}
console.log(`M20: ${count('pass')} passed; dependencies ${dep.numPassedTests}; fixed Perl ${referenceComparisons} comparisons; evidence in ${out}`);
