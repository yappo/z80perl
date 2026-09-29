// Final measurements against the exact inputs saved before the repair.
// Write build/ only: the original audit is immutable evidence.
import fs from 'node:fs';
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
import {image,ownershipInvariant} from '../../../tests/m20/helpers.mjs';
import {runSource,inspectResult} from '../../../build/m20/tools.mjs';
const original=JSON.parse(fs.readFileSync('docs/reviews/z80perl-2026-09-29/machine-results.json'));
const resources=[];
for(const before of original.resources){
 const r=runSource(before.source,{image,maxTstates:before.maxTstates??100000000,traceLimit:0});
 const o=inspectResult(r);
 assert.equal(o.fault,null);
 assert.equal(o.termination,before.maxTstates===20000000?'timeout':'normal');
 if(o.termination==='normal'){
  ownershipInvariant(o,[]);
  if(before.name.startsWith('acyclic')){assert.equal(o.pool.live,0);assert.equal(o.heap.used,0);}
  else assert.equal(o.stdout,Array.from({length:64},(_,i)=>i+1).join(','));
 }
 resources.push({name:before.name,source:before.source,maxTstates:before.maxTstates??100000000,
  before:{termination:before.termination,code:before.code,tstates:before.tstates,cpuHighWaterBytes:before.cpuHighWaterBytes},
  after:{termination:o.termination,code:o.exitCode,stdout:o.stdout,stderr:o.stderr,tstates:o.tstates,
   phases:o.phases,cpuHighWaterBytes:o.cpuHighWaterBytes,pool:o.pool,heap:o.heap,traceCount:o.traceCount,traceTruncated:o.traceTruncated}});
}
const result={binarySha256:createHash('sha256').update(image.binary).digest('hex'),traceLimit:0,resources};
fs.writeFileSync('build/review-final-resources.json',JSON.stringify(result,null,2)+'\n');
console.log(JSON.stringify(resources.map(r=>({name:r.name,before:r.before,after:{...r.after,pool:undefined,heap:undefined}})),null,2));
