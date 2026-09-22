import fs from 'node:fs';
import {execFileSync} from 'node:child_process';
import {createHash} from 'node:crypto';
const out='docs/development/results/m6',env={...process.env,NO_COLOR:'1'};
function run(args){try{const output=execFileSync(process.execPath,args,{encoding:'utf8',env,maxBuffer:16*1024*1024});process.stdout.write(output);return output;}catch(e){process.stdout.write(e.stdout??'');process.stderr.write(e.stderr??'');throw e;}}
run(['tools/m1/build.mjs']);run(['tools/web/build.mjs']);run(['tools/m3/build.mjs']);run(['tools/m4/build.mjs']);run(['tools/m5/build.mjs']);run(['tools/m6/build.mjs']);
run(['node_modules/vitest/vitest.mjs','run','--config','tools/m1/vitest.config.mjs','--reporter=json','--outputFile=build/m6/dependency-tests.json']);
for(const [name,files] of [
 ['m1-tests.tap',['tests/m1/runtime.test.mjs']],['m2-tests.tap',['tests/m2/frontend.test.mjs']],
 ['web-m2-tests.tap',['tests/web/session.test.mjs']],
 ...['m3','m4','m5','m6'].map(stage=>[stage+'-tests.tap',fs.readdirSync('tests/'+stage).filter(f=>f.endsWith('.test.mjs')).map(f=>'tests/'+stage+'/'+f)])])
 fs.writeFileSync('build/m6/'+name,run(['--test','--test-reporter=tap',...files]));
run(['tools/m6/demo.mjs']);run(['tools/web/build.mjs','--m6']);
fs.writeFileSync('build/m6/dependency-tests.json',fs.readFileSync('build/m6/dependency-tests.json','utf8').split(process.cwd()+'/').join(''));
const artifacts=['interpreter.bin','interpreter.lst','interpreter.sym','build-report.json','parser-report.json','parser-tables.inc','parser-tables.bin','parser.output',
 'dependency-tests.json','m1-tests.tap','m2-tests.tap','web-m2-tests.tap','m3-tests.tap','m4-tests.tap','m5-tests.tap','m6-tests.tap',
 'diagnostics-observations.json','capacity-observations.json','session-observations.json','demo-result.json'];
fs.mkdirSync(out,{recursive:true});for(const f of artifacts)fs.copyFileSync('build/m6/'+f,out+'/'+f);
const hash=f=>createHash('sha256').update(fs.readFileSync(f)).digest('hex');
fs.writeFileSync(out+'/manifest.json',JSON.stringify({command:'npm run record:m6',recordedAt:new Date().toISOString(),files:Object.fromEntries(artifacts.map(f=>[f,hash(out+'/'+f)]))},null,2)+'\n');
console.log('M6 evidence saved without overwriting historical milestone evidence.');
