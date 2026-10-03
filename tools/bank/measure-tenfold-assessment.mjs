import fs from 'node:fs';
import path from 'node:path';
import {createHash} from 'node:crypto';
import {spawnSync} from 'node:child_process';
import assert from 'node:assert/strict';
import {createBankMachine} from './run.mjs';
const hash=b=>createHash('sha256').update(b).digest('hex');
const [imagePath,output,shardText='0',shardsText='1']=process.argv.slice(2);
if(!imagePath||!output)throw Error('usage: measure-tenfold-assessment.mjs image.json output.json [shard shards]');
const shard=Number(shardText),shards=Number(shardsText);
assert(Number.isInteger(shards)&&shards>0&&Number.isInteger(shard)&&shard>=0&&shard<shards);
const inputPath='tests/performance/b8-tenfold-assessment.json',inputBytes=fs.readFileSync(inputPath),input=JSON.parse(inputBytes);
const imageBytes=fs.readFileSync(imagePath),image=JSON.parse(imageBytes);
const cases=input.cases.filter((_,i)=>i%shards===shard);
const results=[];
const report={imageSha256:hash(imageBytes),inputFileSha256:hash(inputBytes),ramPages:input.ramPages,maxTstates:20_000_000_000,shard,shards,expectedCount:cases.length,
 timing:'T-state comparison only; elapsed time includes concurrent host load and is not evidence for wall-time speedup.',results};
fs.mkdirSync(path.dirname(output),{recursive:true});
for(const item of cases){
 assert.equal(hash(item.source),item.sha256);
 const reference=spawnSync('build/m0/reference/perl-5.44.0/perl',['-Ibuild/m0/reference/perl-5.44.0/lib','-e',item.source],{encoding:'utf8',timeout:30000,maxBuffer:16*1024*1024});
 const phases=[];
 const machine=createBankMachine(image,item.source,{name:'case.pl',ramPages:input.ramPages,maxTstates:report.maxTstates,traceLimit:0,observePhase:e=>phases.push(e)});
 const start=performance.now();machine.run();
 const actual={stdout:Buffer.from(machine.stdout).toString('utf8'),stderr:Buffer.from(machine.stderr).toString('utf8'),exitCode:machine.exitCode,termination:machine.termination,fault:machine.fault};
 const fixedPerl={stdout:reference.stdout,stderr:reference.stderr,status:reference.status,error:reference.error?.message??null};
 const row={name:item.name,category:item.category,sourceSha256:item.sha256,tstates:machine.cpu.getState().tstates,elapsedMilliseconds:performance.now()-start,phases,actual,fixedPerl,
 fixedPerlMatch:actual.stdout===fixedPerl.stdout&&actual.stderr===fixedPerl.stderr&&actual.exitCode===0&&fixedPerl.status===0};
 results.push(row);report.complete=results.length===cases.length;
 fs.writeFileSync(output,JSON.stringify(report,null,2)+'\n');
 console.log(JSON.stringify({name:row.name,tstates:row.tstates,exitCode:actual.exitCode,termination:actual.termination,fixedPerlMatch:row.fixedPerlMatch}));
}
