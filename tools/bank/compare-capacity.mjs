import fs from 'node:fs';
import path from 'node:path';
import {createHash} from 'node:crypto';
import {spawnSync} from 'node:child_process';
import {createBankMachine} from './run.mjs';
import {checkBankOwnership,readU32} from '../shared/bank-inspect.mjs';
const directory='docs/development/results/review-corrections-2026-09-29',cases=new Map(),oldLimits=new Set([26,36,38,41,42,43,47,52]);
for(const file of fs.readdirSync(directory).filter(f=>f.endsWith('-observations.json')))for(const row of JSON.parse(fs.readFileSync(directory+'/'+file)))if(typeof row.source==='string'&&row.code!==undefined&&!cases.has(row.source))cases.set(row.source,{...row,file});
const imageText=fs.readFileSync(process.env.BANK_IMAGE_PATH??'build/bank/runtime/image.json','utf8'),image=JSON.parse(imageText),s=image.kernel.symbols;
const hash=b=>createHash('sha256').update(b).digest('hex'),ref=path.resolve('build/m0/reference/perl-5.44.0');
const env={...Object.fromEntries(Object.entries(process.env).filter(([k])=>!k.startsWith('PERL'))),LANG:'C',LC_ALL:'C'};
const version=spawnSync(ref+'/perl',['-I'+ref+'/lib','-e','print $^V'],{env});if(version.status!==0||version.stdout.toString()!=='v5.44.0')throw Error('Fixed Perl unavailable');
const output=process.env.BANK_REPORT??'build/bank/capacity-comparison.json',progress=output.replace(/\.json$/,'.jsonl'),temporary=fs.mkdtempSync(path.resolve('build/bank/perl-'));
const results=[],ramPages=Number(process.env.BANK_RAM_PAGES??256),selected=[...cases.values()].filter(c=>oldLimits.has(c.code)&&(!process.argv[2]||c.name===process.argv[2]));
if(!selected.length)throw Error('No capacity cases selected');fs.writeFileSync(progress,'');
try{for(const c of selected){
 fs.writeFileSync(temporary+'/case.pl',c.source);const reference=spawnSync(ref+'/perl',['-I'+ref+'/lib','case.pl'],{cwd:temporary,env,timeout:10000,maxBuffer:16*1024*1024});
 const m=createBankMachine(image,c.source,{name:'case.pl',ramPages,maxTstates:20_000_000_000,traceLimit:0}).run();
 const actual={stdout:Buffer.from(m.stdout).toString(),stderr:Buffer.from(m.stderr).toString(),code:m.exitCode,termination:m.termination,fault:m.fault};
 const expected={stdout:reference.stdout.toString(),stderr:reference.stderr.toString(),status:reference.status,signal:reference.signal};
 const ownership=m.exitCode===0?checkBankOwnership(m.memory,s,{unitRoots:[readU32(m.memory.peekCpu(s.M32_UNIT,4))]}).problems:[];
 const passed=m.exitCode===0&&m.termination==='normal'&&expected.status===0&&expected.stdout===actual.stdout&&expected.stderr===actual.stderr&&!ownership.length;
 const row={name:c.name,file:c.file,source:c.source,bytes:Buffer.byteLength(c.source),sha256:hash(c.source),oldCode:c.code,oldStderr:c.stderr,ramPages,passed,actual,expected,ownership,tstates:m.cpu.getState().tstates,bankWrites:m.bankWrites,memoryWrites:m.memoryWrites,cpuStack:65534-m.minSp,freePages:m.memory.read(s.MM_FREE_COUNT)|m.memory.read(s.MM_FREE_COUNT+1)<<8};
 results.push(row);fs.appendFileSync(progress,JSON.stringify(row)+'\n');console.log(JSON.stringify({name:c.name,passed,actual,expected,tstates:row.tstates,ownership}));
}}finally{fs.rmSync(temporary,{recursive:true});fs.writeFileSync(output,JSON.stringify({imageSha256:hash(imageText),ramPages,count:results.length,failures:results.filter(r=>!r.passed).length,results},null,2)+'\n');}
if(results.some(r=>!r.passed))process.exitCode=1;
