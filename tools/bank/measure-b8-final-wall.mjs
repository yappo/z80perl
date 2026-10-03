// Run from the repository root after all other development tests have finished.
import fs from 'node:fs';
import path from 'node:path';
import {pathToFileURL} from 'node:url';
import {gunzipSync} from 'node:zlib';
import {createHash} from 'node:crypto';
import assert from 'node:assert/strict';
const {createBankMachine}=await import(pathToFileURL(path.resolve('tools/bank/run.mjs')));
const hash=x=>createHash('sha256').update(x).digest('hex');
const beforeBytes=fs.readFileSync('docs/development/results/bank-b7/image.json');
const afterBytes=fs.readFileSync('build/bank/runtime/image.json');
const baselineBytes=fs.readFileSync('docs/development/results/bank-b7/performance.json.gz');
const baseline=JSON.parse(gunzipSync(baselineBytes));
const images={B7:JSON.parse(beforeBytes),B8:JSON.parse(afterBytes)};
assert.equal(hash(beforeBytes),baseline.imageSha256);
const report={method:'Two sequential pairs per original, B7/B8 then B8/B7, same host, current public CPU and pin-bus runner, no additional measurement callbacks. Development tests finished before starting. Other OS activity is not controlled; two samples do not establish statistical confidence.',node:process.version,ramPages:256,maxTstates:20000000000,traceLimit:0,baselineSha256:hash(baselineBytes),images:{B7:hash(beforeBytes),B8:hash(afterBytes)},complete:false,results:[]};
const output=process.argv[2];assert(output&&!fs.existsSync(output),'Provide a new output path');
for (const original of baseline.results) {
 assert.equal(hash(original.source),original.sourceSha256);
 const results={name:original.name,sourceSha256:original.sourceSha256,sourceBytes:original.sourceBytes,samples:{B7:[],B8:[]}};
 for (const version of ['B7','B8','B8','B7']) {
  const m=createBankMachine(images[version],original.source,{name:'case.pl',ramPages:256,maxTstates:20000000000,traceLimit:0});
  const started=performance.now();m.run();const wallMilliseconds=performance.now()-started;
  assert.equal(m.fault,null);assert.equal(m.exitCode,0);assert.equal(m.termination,'normal');
  assert.equal(hash(Buffer.from(m.stdout)),original.stdout.sha256);assert.equal(hash(Buffer.from(m.stderr)),original.stderr.sha256);
  results.samples[version].push({wallMilliseconds,tstates:m.cpu.getState().tstates,stdoutSha256:original.stdout.sha256,stderrSha256:original.stderr.sha256});
 }
 for(const v of ['B7','B8']){assert.equal(results.samples[v][0].tstates,results.samples[v][1].tstates);results[v]={tstates:results.samples[v][0].tstates,wallMilliseconds:results.samples[v].reduce((n,r)=>n+r.wallMilliseconds,0)/2};}
 results.wallSpeedup=results.B7.wallMilliseconds/results.B8.wallMilliseconds;
 results.tstateSpeedup=results.B7.tstates/results.B8.tstates;
 report.results.push(results);report.complete=report.results.length===baseline.results.length;
 fs.writeFileSync(output,JSON.stringify(report,null,2)+'\n');
 console.log(JSON.stringify(results));
 await new Promise(resolve=>setImmediate(resolve));
}
