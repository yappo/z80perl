// Whole-program comparisons. Inputs are compatible with both numeric models.
import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
import {performance} from 'node:perf_hooks';
import {PerlComputer,loadBankImage,ByteInput,encodeSources} from '../../build/bank/tools.mjs';
import {reference} from './reference.mjs';
const dir='build/m39/workload-cost';fs.mkdirSync(dir,{recursive:true});
const versions=[
  ['m38','build/m38/reproduction/image.json','14e9777d1085f5ca8eeb986ef17de5723d70fd643ffc08653b2f65eb2b10a493'],
  ['m39','build/m39/final/image.json','70c76f63148370b06c344bad39d87fb2ac984cef64433543105f282fa6f1f9e2'],
].map(([name,file,hash])=>{const bytes=fs.readFileSync(file);assert.equal(createHash('sha256').update(bytes).digest('hex'),hash);return {name,hash,image:JSON.parse(bytes)};});
const inputs=fs.readdirSync('tools/m39/workloads').filter(f=>f.endsWith('.pl')).sort();
const records=[];
for(const file of inputs){
  const id=file.slice(0,-3),code=fs.readFileSync(path.join('tools/m39/workloads',file),'utf8');
  const ref=reference('workload-'+id,code);assert.equal(ref.status,0,ref.stderr);
  for(const v of versions){
    const destination=path.join(dir,`${id}-${v.name}.json`);
    if(fs.existsSync(destination)&&!process.env.RERUN){
      const r=JSON.parse(fs.readFileSync(destination));assert.equal(r.code,code);assert.equal(r.hash,v.hash);
      assert.equal(r.termination,'normal');assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
      records.push(r);console.log('saved',id,v.name);continue;
    }
    const phases=[];let m;
    m=new PerlComputer({memory:loadBankImage(v.image,{ramPages:256}),
      input:new ByteInput(encodeSources([{name:'case.pl',bytes:Buffer.from(code)}])),
      maxTstates:500_000_000,traceLimit:4096,
      observePhase:e=>phases.push({...e,ops:m.traceCount,memoryWrites:m.memoryWrites,bankWrites:m.bankWrites})});
    const start=performance.now();m.run();const wallMs=performance.now()-start,r=m.result();
    const p=k=>phases.find(x=>x.phase===k)?.tstates;
    const timings={startup:p(0),input:p(1)-p(0),parse:p(2)-p(1),prepare:p(3)-p(2),run:p(4)-p(3),shutdown:r.state.tstates-p(4)};
    const record={id,code,image:v.name,hash:v.hash,reference:ref,stdout:Buffer.from(r.stdout).toString(),stderr:Buffer.from(r.stderr).toString(),
      exitCode:r.exitCode,termination:r.termination,fault:r.fault,total:r.state.tstates,timings,phases,wallMs};
    fs.writeFileSync(destination,JSON.stringify(record,null,2)+'\n');
    assert.equal(record.termination,'normal',JSON.stringify(record));assert.equal(record.stdout,ref.stdout);assert.equal(record.stderr,ref.stderr);
    assert.equal(Object.values(timings).reduce((a,b)=>a+b,0),record.total);
    records.push(record);console.log(JSON.stringify({id,image:v.name,total:record.total,timings,wallMs:Math.round(wallMs)}));
  }
}
const summary=inputs.map(file=>{
  const id=file.slice(0,-3),a=records.find(r=>r.id===id&&r.image==='m38'),b=records.find(r=>r.id===id&&r.image==='m39');
  const ratio=(oldValue,newValue)=>({old:oldValue,new:newValue,extra:newValue-oldValue,increasePercent:100*(newValue-oldValue)/oldValue,ratio:newValue/oldValue});
  return {id,run:ratio(a.timings.run,b.timings.run),parse:ratio(a.timings.parse,b.timings.parse),total:ratio(a.total,b.total),
    extraByPhase:Object.fromEntries(Object.keys(a.timings).map(k=>[k,b.timings[k]-a.timings[k]]))};
});
fs.writeFileSync(path.join(dir,'summary.json'),JSON.stringify(summary,null,2)+'\n');
console.log(JSON.stringify(summary));
