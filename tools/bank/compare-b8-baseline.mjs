import fs from 'node:fs';
import {gunzipSync} from 'node:zlib';
import {createHash} from 'node:crypto';
import assert from 'node:assert/strict';
import {compareObservable} from './comparison.mjs';
const hash=b=>createHash('sha256').update(b).digest('hex');
const baseline='docs/development/results/bank-b7',current=process.env.BANK_COMPARISON_DIRECTORY??'build/bank/b8';
const old=new Map(),now=new Map(),baselineFiles={};
for(let i=0;i<8;i++){
 const file=`${baseline}/corpus-${i}.json.gz`,bytes=fs.readFileSync(file);baselineFiles[file]=hash(bytes);
 for(const r of JSON.parse(gunzipSync(bytes)).results){assert.equal(hash(r.source),r.sha256);assert(!old.has(r.sha256));old.set(r.sha256,r);}
}
const reports=process.argv.slice(2);assert(reports.length);
for(const file of reports){const r=JSON.parse(fs.readFileSync(file));assert.equal(r.count,r.expectedCount);assert(!r.interrupted);
 for(const row of r.results){assert.equal(hash(row.source),row.sha256);assert(!now.has(row.sha256));now.set(row.sha256,row);}
}
assert.equal(old.size,1706);assert.equal(now.size,old.size);
const results=[...old].map(([sha256,before])=>{
 const after=now.get(sha256);assert(after,'Missing original');assert.equal(after.source,before.source);
 const a=after.actual,b=before.actual,observable=compareObservable(after.source,{stdout:a.stdout,stderr:a.stderr,success:a.code===0},{stdout:b.stdout,stderr:b.stderr,success:b.code===0});
 const state=['code','termination','fault'].every(key=>a[key]===b[key]);
 return {sourceSha256:sha256,name:after.name,passed:state&&observable.equal,exact:state&&observable.exact,reason:observable.reason,baselineTstates:before.tstates,tstates:after.tstates,
  ...(!(state&&observable.equal)?{actual:a,baseline:b}:{})};
});
const report={count:results.length,passed:results.every(r=>r.passed),exact:results.filter(r=>r.exact).length,identity:results.filter(r=>r.passed&&!r.exact).length,baselineFiles,results};
fs.writeFileSync(`${current}/baseline-comparison.json`,JSON.stringify(report,null,2)+'\n');console.log({...report,results:undefined});
if(!report.passed)process.exitCode=1;
