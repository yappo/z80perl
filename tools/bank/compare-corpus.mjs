import fs from 'node:fs';
import path from 'node:path';
import {createHash} from 'node:crypto';
import {spawnSync} from 'node:child_process';
import {createBankMachine} from './run.mjs';
import {scheduleCorpus} from './corpus-schedule.mjs';
import {gunzipSync} from 'node:zlib';
import {corpusCosts} from './corpus-costs.mjs';

const shard=Number(process.argv[2]??0),shards=Number(process.argv[3]??1);
if(!Number.isInteger(shard)||!Number.isInteger(shards)||shards<1||shard<0||shard>=shards)throw Error('Expected shard index and count');
const maxTstates=Number(process.env.BANK_MAX_TSTATES??1_000_000_000);
if(!Number.isSafeInteger(maxTstates)||maxTstates<1)throw Error('Invalid comparison T-state ceiling');
const imageText=fs.readFileSync(process.env.BANK_IMAGE_PATH??'build/bank/runtime/image.json','utf8'),image=JSON.parse(imageText),hash=x=>createHash('sha256').update(x).digest('hex');
const directory='docs/development/results/review-corrections-2026-09-29',cases=new Map(),references=new Map();
for(const file of fs.readdirSync(directory).filter(f=>f.endsWith('-observations.json')).sort()){
 for(const row of JSON.parse(fs.readFileSync(directory+'/'+file))){
  if(typeof row.source!=='string')continue;
  if(row.kind==='Perl 5.44.0 comparison')references.set(row.source,row);
  if(row.code!==undefined&&!cases.has(row.source))cases.set(row.source,{...row,file});
 }
}
const obsoleteCapacity=new Set([26,36,38,41,42,43,47,52]);
const status=new Map([[0,0],[5,9],[21,31],[22,29],[23,32],[33,14],[35,35],[39,24],[40,20],[44,23],[45,21],[46,22],[48,3],[50,10],[51,25],[53,19],[54,27]]);
const corpus=[...cases.values()],excluded=corpus.filter(c=>obsoleteCapacity.has(c.code));
const skipReports=process.env.BANK_EXCLUDE_REPORTS?.split(',')??[];
const excludedReports=skipReports.map(p=>{
 const bytes=fs.readFileSync(p),report=JSON.parse(bytes);
 if(report.imageSha256!==hash(imageText)||report.count!==report.results.length||report.results.some(r=>hash(r.source)!==r.sha256))throw Error('Invalid exclusion report: '+p);
 return {path:p,sha256:hash(bytes),report};
});
const assignedElsewhere=new Set(excludedReports.flatMap(({report})=>report.results.map(r=>r.source)));
const schedule=process.env.BANK_SCHEDULE??'round-robin';
const costPath=process.env.BANK_COST_REPORT;
const costBytes=costPath?fs.readFileSync(costPath):null;
const inputs=corpus.filter(c=>!obsoleteCapacity.has(c.code));
const measuredCosts=costBytes?corpusCosts(inputs,JSON.parse(costPath.endsWith('.gz')?gunzipSync(costBytes):costBytes)):new Map();
const assignment=scheduleCorpus(inputs,shards,{mode:schedule,excluded:assignedElsewhere,measuredCosts});
const selected=assignment.groups[shard];
const retry=process.env.BANK_RETRY?new Set(JSON.parse(fs.readFileSync(process.env.BANK_RETRY)).results.filter(c=>!c.passed).map(c=>c.source)):null;
const output=process.env.BANK_REPORT??`build/bank/corpus-${shard}-of-${shards}.json`,progress=output.replace(/\.json$/,'.jsonl');fs.writeFileSync(progress,'');
const ref=path.resolve('build/m0/reference/perl-5.44.0'),env={...Object.fromEntries(Object.entries(process.env).filter(([k])=>!k.startsWith('PERL'))),LANG:'C',LC_ALL:'C'};
const version=spawnSync(ref+'/perl',['-I'+ref+'/lib','-e','print $^V'],{env});if(version.status!==0||version.stdout.toString()!=='v5.44.0')throw Error('Fixed Perl unavailable');
const temporary=fs.mkdtempSync(path.resolve('build/bank/perl-')),results=[];
let interrupted=false;
const stop=()=>{interrupted=true;};process.once('SIGINT',stop);process.once('SIGTERM',stop);
try{
 for(const c of selected){
  if(retry&&!retry.has(c.source))continue;
  const m=createBankMachine(image,c.source,{name:'case.pl',maxTstates,traceLimit:0}).run();
  const actual={stdout:Buffer.from(m.stdout).toString(),stderr:Buffer.from(m.stderr).toString(),code:m.exitCode,termination:m.termination,fault:m.fault};
  const expected={stdout:c.stdout,stderr:c.stderr,code:status.get(c.code),termination:c.code?'abnormal':'normal',fault:null};
  if(expected.code===undefined)throw Error('Unmapped previous status '+c.code);
  fs.writeFileSync(temporary+'/case.pl',c.source);const integer=references.get(c.source)?.integer??false;
  const p=spawnSync(ref+'/perl',['-I'+ref+'/lib',...(integer?['-Minteger']:[]),'case.pl'],{cwd:temporary,env,timeout:10000,maxBuffer:16*1024*1024});
  const reference={integer,status:p.status,signal:p.signal,stdout:p.stdout.toString(),stderr:p.stderr.toString(),error:p.error?.code};
  const referenceMatched=p.status!==null&&(p.status===0)===(actual.code===0)&&reference.stdout===actual.stdout&&reference.stderr===actual.stderr;
  const row={name:c.name,file:c.file,source:c.source,bytes:Buffer.byteLength(c.source),sha256:hash(c.source),passed:JSON.stringify(actual)===JSON.stringify(expected),actual,expected,reference,referenceMatched,tstates:m.cpu.getState().tstates,previousTstates:c.tstates,bankWrites:m.bankWrites,memoryWrites:m.memoryWrites,cpuStack:65534-m.minSp,freePages:m.memory.read(image.kernel.symbols.MM_FREE_COUNT)|m.memory.read(image.kernel.symbols.MM_FREE_COUNT+1)<<8};
  results.push(row);fs.appendFileSync(progress,JSON.stringify(row)+'\n');
  if(!row.passed)console.log(JSON.stringify({name:row.name,source:row.source,expected,actual}));
  if(results.length%25===0)console.log(`${results.length}/${selected.length} inputs, ${results.filter(r=>!r.passed).length} differences`);
  await new Promise(resolve=>setImmediate(resolve));if(interrupted)break;
 }
}finally{fs.rmSync(temporary,{recursive:true});fs.writeFileSync(output,JSON.stringify({imageSha256:hash(imageText),maxTstates,corpus:corpus.length,shard,shards,skipReports,
 schedule,costReport:costPath?{path:costPath,sha256:hash(costBytes)}:null,
 estimatedTstates:assignment.costs[shard],assignment:selected.map(c=>({sha256:hash(c.source),estimatedTstates:measuredCosts.get(c.source)??c.tstates??1})),
 exclusionReports:excludedReports.map(({path,sha256})=>({path,sha256})),
 expectedCount:retry?selected.filter(c=>retry.has(c.source)).length:selected.length,interrupted,excludedCapacity:excluded.map(c=>({source:c.source,name:c.name,code:c.code,file:c.file})),count:results.length,failures:results.filter(r=>!r.passed).length,referenceMatched:results.filter(r=>r.referenceMatched).length,results},null,2)+'\n');}
console.log(`${results.length} comparisons; ${results.filter(r=>!r.passed).length} differences`);
if(interrupted||results.some(r=>!r.passed))process.exitCode=1;
