// Investigation only: shorten taken DJNZ branches in an in-memory image copy.
// Keep every address and the original exit JP unchanged. No runtime files edited.
import fs from 'node:fs';
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
import {PerlComputer,loadBankImage,ByteInput,encodeSources} from '../../build/bank/tools.mjs';
const bytes=fs.readFileSync('build/m39/final/image.json');
const hash=createHash('sha256').update(bytes).digest('hex');
assert.equal(hash,'70c76f63148370b06c344bad39d87fb2ac984cef64433543105f282fa6f1f9e2');
const original=JSON.parse(bytes),image=structuredClone(original),patches=[],inventory=[];
for(const [index,section]of image.kernel.sections.entries()){
  const rows=JSON.parse(fs.readFileSync(`build/m39/final/kernel-${index}.listing.json`));
  for(let i=0;i<rows.length;i++){
    const a=rows[i],b=rows[i+1],c=rows[i+2];
    if(!/^DJNZ kernel_loop_/i.test(a.source))continue;
    assert.equal(a.bytes[0],0x10);assert.equal(a.bytes[1],3);
    assert.equal(b.bytes[0],0xc3);assert.equal(c.bytes[0],0xc3);
    assert.equal(b.address,a.address+2);assert.equal(c.address,a.address+5);
    assert.equal(b.bytes[1]+b.bytes[2]*256,a.address+8);
    const target=c.bytes[1]+c.bytes[2]*256,delta=target-(a.address+2);
    const item={section:index,files:section.files,address:a.address,target,delta,eligible:delta>=-128&&delta<=127};
    inventory.push(item);if(!item.eligible)continue;
    const offset=a.address-section.origin+1,page=section.firstPage+Math.floor(offset/4096);
    const p=image.pages.find(p=>p.id===page);assert.equal(p.bytes[offset%4096],3);
    p.bytes[offset%4096]=delta&255;patches.push(item);
  }
}
const dir='build/m39/linked-loop-probe';fs.mkdirSync(dir,{recursive:true});
fs.writeFileSync(dir+'/inventory.json',JSON.stringify({hash,total:inventory.length,eligible:patches.length,inventory},null,2)+'\n');
console.log(JSON.stringify({total:inventory.length,eligible:patches.length,numeric:patches.filter(p=>p.section===27||p.section===28).length}));
const selected=process.argv.slice(2),results=[];
for(const id of (selected.length?selected:['order-totals','word-counts','object-ledger','status-report','checksum'])){
  const base=JSON.parse(fs.readFileSync(`build/m39/workload-cost/${id}-m39.json`));
  assert.equal(base.hash,hash);assert.equal(base.code,fs.readFileSync(`tools/m39/workloads/${id}.pl`,'utf8'));
  const phases=[];let m;
  m=new PerlComputer({memory:loadBankImage(image,{ramPages:256}),input:new ByteInput(encodeSources([{name:'case.pl',bytes:Buffer.from(base.code)}])),maxTstates:500_000_000,traceLimit:0,
    observePhase:e=>phases.push({...e,ops:m.traceCount,memoryWrites:m.memoryWrites,bankWrites:m.bankWrites})});
  m.run();const r=m.result();assert.equal(r.termination,'normal');assert.equal(r.exitCode,0);
  assert.equal(Buffer.from(r.stdout).toString(),base.stdout);assert.equal(Buffer.from(r.stderr).toString(),base.stderr);
  const phase=k=>phases.find(p=>p.phase===k),basePhase=k=>base.phases.find(p=>p.phase===k);
  for(const k of [0,1,2,3,4])for(const count of ['ops','memoryWrites','bankWrites'])assert.equal(phase(k)[count],basePhase(k)[count],`${id} ${k} ${count}`);
  const record={id,hash,patches:patches.length,termination:r.termination,stdout:base.stdout,stderr:base.stderr,phases,
    parse:{old:base.timings.parse,candidate:phase(2).tstates-phase(1).tstates},run:{old:base.timings.run,candidate:phase(4).tstates-phase(3).tstates}};
  for(const key of ['parse','run']){const v=record[key];v.saved=v.old-v.candidate;v.reductionPercent=100*v.saved/v.old;}
  results.push(record);fs.writeFileSync(dir+'/'+id+'.json',JSON.stringify(record,null,2)+'\n');
  console.log(JSON.stringify(record));
}
fs.writeFileSync(dir+'/summary.json',JSON.stringify(results,null,2)+'\n');
