import fs from 'node:fs';
import {execFileSync} from 'node:child_process';
import {hash,sourceSnapshot} from './snapshot.mjs';
const out='build/m7';fs.mkdirSync(out,{recursive:true});
const env={...process.env,NO_COLOR:'1'};delete env.FORCE_COLOR;
function run(args){
 try{return execFileSync(process.execPath,args,{encoding:'utf8',env,maxBuffer:32*1024*1024});}
 catch(e){process.stdout.write(e.stdout??'');process.stderr.write(e.stderr??'');throw e;}
}
for(const file of ['tools/m1/build.mjs','tools/web/build.mjs',...['m3','m4','m5','m6'].map(s=>`tools/${s}/build.mjs`)])
 process.stdout.write(run([file]));
process.stdout.write(run(['node_modules/vitest/vitest.mjs','run','--config','tools/m1/vitest.config.mjs','--reporter=json','--outputFile='+out+'/dependency-tests.json']));
const dep=JSON.parse(fs.readFileSync(out+'/dependency-tests.json'));
if(dep.numFailedTests||dep.numPendingTests||dep.numTodoTests||!dep.success)throw Error('Dependency tests failed or skipped');
const suites=[{name:'dependencies',tests:dep.numTotalTests,passed:dep.numPassedTests,failed:dep.numFailedTests,skipped:dep.numPendingTests??0}];
for(const stage of ['m1','m2','web','m3','m4','m5','m6','m7']){
 const files=fs.readdirSync('tests/'+stage).filter(f=>f.endsWith('.test.mjs')).sort().map(f=>'tests/'+stage+'/'+f);
 const tap=run(['--test','--test-reporter=tap',...files]);
 fs.writeFileSync(`${out}/${stage}-tests.tap`,tap);
 const count=key=>{const found=[...tap.matchAll(new RegExp('^# '+key+' (\\d+)$','gm'))];if(found.length!==1)throw Error('Missing TAP total '+key);return Number(found[0][1]);};
 const totals={name:stage,tests:count('tests'),passed:count('pass'),failed:count('fail'),skipped:count('skipped')};
 if(totals.failed||totals.skipped||count('cancelled')||count('todo')||totals.tests!==totals.passed)throw Error(stage+' not completely passing');
 suites.push(totals);console.log(`${stage}: ${totals.passed}/${totals.tests}`);
}
process.stdout.write(run(['tools/m7/demo.mjs']));
process.stdout.write(run(['tools/web/build.mjs','--m6']));
// Keep prior evidence immutable; collect the final core artifacts under M7.
for(const f of ['interpreter.bin','interpreter.lst','interpreter.sym','build-report.json','parser-report.json','parser-tables.bin','parser-tables.inc','parser.output'])fs.copyFileSync('build/m6/'+f,out+'/'+f);
const clean=s=>s.split(process.cwd()+'/').join('');
fs.writeFileSync(out+'/dependency-tests.json',clean(fs.readFileSync(out+'/dependency-tests.json','utf8')));
const versions={node:process.version,npm:execFileSync('npm',['--version'],{encoding:'utf8'}).trim(),python:execFileSync('python3',['--version'],{encoding:'utf8'}).trim(),
 bison:execFileSync(process.env.BISON??'bison',['--version'],{encoding:'utf8'}).split('\n')[0],platform:process.platform,arch:process.arch};
fs.writeFileSync(out+'/summary.json',JSON.stringify({versions,suites,total:suites.reduce((n,s)=>n+s.tests,0),passed:suites.reduce((n,s)=>n+s.passed,0),
 acceptanceComparisons:JSON.parse(fs.readFileSync(out+'/acceptance.json')).comparisons.length,
 z80BinarySha256:hash(out+'/interpreter.bin'),source:sourceSnapshot()},null,2)+'\n');
if(process.argv.includes('--save')){
 const dest='docs/development/results/m7';fs.mkdirSync(dest,{recursive:true});
 const names=['summary.json','acceptance.json','memory-map.json','demo-result.json','dependency-tests.json',...suites.filter(s=>s.name!=='dependencies').map(s=>s.name+'-tests.tap'),
  'interpreter.bin','interpreter.lst','interpreter.sym','build-report.json','parser-report.json','parser-tables.bin','parser-tables.inc','parser.output'];
 for(const name of names)fs.copyFileSync(out+'/'+name,dest+'/'+name);
 fs.writeFileSync(dest+'/manifest.json',JSON.stringify({command:'npm run record:m7',recordedAt:new Date().toISOString(),files:Object.fromEntries(names.map(n=>[n,hash(dest+'/'+n)]))},null,2)+'\n');
}
console.log(`M7 acceptance: ${suites.reduce((n,s)=>n+s.passed,0)} passed; outputs in ${out}`);
