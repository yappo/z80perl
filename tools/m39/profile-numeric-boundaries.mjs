// Read-only function-entry observations through public bus pins. Runtime unchanged.
import fs from 'node:fs';
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
import {PerlComputer,loadBankImage,ByteInput,encodeSources} from '../../build/bank/tools.mjs';
const bytes=fs.readFileSync('build/m39/final/image.json'),image=JSON.parse(bytes);
const hash=createHash('sha256').update(bytes).digest('hex');
assert.equal(hash,'70c76f63148370b06c344bad39d87fb2ac984cef64433543105f282fa6f1f9e2');
const names=['SCALAR32_CAPTURE','N39_LOAD','VERSION39_COMPARE_POSSIBLE','VERSION39_IS_OBJECT','N39_OPERATION','N39_COMPARE','U64_ZERO','U64_COPY','N39_COPY_SLOT','RUN32_CLEANUP','INHERITANCE34_VALIDATE','B39_PEEK'];
const watched=new Map();
for(const name of names){const addr=image.kernel.symbols[name],base=image.kernel.symbolPages[name];assert.ok(Number.isInteger(addr)&&Number.isInteger(base));const relative=addr-(base===0x8000?0:0x2000);watched.set(`${base+Math.floor(relative/4096)}:${relative%4096}`,name);}
for(const name of ['BANK_CALL','BANK_CALL_KNOWN']){const addr=image.symbols[name];watched.set(`${0x8000+Math.floor(addr/4096)}:${addr%4096}`,name);}
const dir='build/m39/boundary-profile';fs.mkdirSync(dir,{recursive:true});
for(const id of (process.argv.length>2?process.argv.slice(2):['compare','add','bit-and'])){
  const base=JSON.parse(fs.readFileSync(`build/m39/numeric-cost/${id}-16-m39.json`));assert.equal(base.hash,hash);
  const counts={},gateTargets={},intervals=[],pending=[],phases=[];let m,lastKey='',lastTick=-10;
  const observe=e=>{
    if(e.kind!=='memory-read'||!m.pins.m1)return;
    // A slice endpoint can be observed again before the next tick.
    const key=`${e.page}:${e.offset}`,duplicate=key===lastKey&&e.tstates-lastTick<=1;lastKey=key;lastTick=e.tstates;
    if(duplicate)return;
    if(pending.length&&pending.at(-1).returnAddress===e.address){
      const sp=m.cpu.getState().registers.sp,frame=pending.at(-1);
      if(sp===((frame.sp+2)&65535)){pending.pop();intervals.push({name:frame.name,tstates:e.tstates-frame.start});}
    }
    const name=watched.get(key);if(!name)return;counts[name]=(counts[name]??0)+1;
    if(name==='BANK_CALL_KNOWN'){
      const sp=m.cpu.getState().registers.sp,ret=m.memory.peekCpu(sp,2),args=m.memory.peekCpu(ret[0]+256*ret[1],4);
      const page=0x8000+args[0],address=args[2]+256*args[3];
      const target=Object.entries(image.kernel.symbols).find(([n,a])=>a===address&&image.kernel.symbolPages[n]===page)?.[0]??`${page}:${address}`;
      gateTargets[target]=(gateTargets[target]??0)+1;
    }
    if(name==='VERSION39_COMPARE_POSSIBLE'||name==='INHERITANCE34_VALIDATE'){
      const sp=m.cpu.getState().registers.sp,ret=m.memory.peekCpu(sp,2);
      pending.push({name,start:e.tstates,sp,returnAddress:ret[0]+256*ret[1]});
    }
  };
  m=new PerlComputer({memory:loadBankImage(image,{ramPages:256}),input:new ByteInput(encodeSources([{name:'case.pl',bytes:Buffer.from(base.case.code)}])),maxTstates:200_000_000,traceLimit:4096,
    observePhase:e=>{phases.push(e);if(e.phase===3)m.options.observeBus=observe;if(e.phase===4){m.options.observeBus=null;m.stop();}}});
  m.run();assert.equal(m.termination,'stopped');assert.equal(phases.at(-1).phase,4);
  for(const phase of [1,2,3,4])assert.equal(phases.find(p=>p.phase===phase).tstates,base.samples.find(p=>p.phase===phase).tstates);
  assert.equal(pending.length,0);
  for(const name of ['VERSION39_COMPARE_POSSIBLE','INHERITANCE34_VALIDATE'])assert.equal(intervals.filter(x=>x.name===name).length,counts[name]??0);
  assert.equal(Object.values(gateTargets).reduce((a,b)=>a+b,0),counts.BANK_CALL_KNOWN);
  const record={id,hash,counts,gateTargets,run:phases.at(-1).tstates-phases.find(p=>p.phase===3).tstates,
    intervalTotals:Object.fromEntries(['VERSION39_COMPARE_POSSIBLE','INHERITANCE34_VALIDATE'].map(name=>{const values=intervals.filter(x=>x.name===name).map(x=>x.tstates);return [name,{calls:values.length,total:values.reduce((a,b)=>a+b,0),min:Math.min(...values),max:Math.max(...values)}]})),intervals};
  fs.writeFileSync(dir+'/'+id+'.json',JSON.stringify(record,null,2)+'\n');console.log(JSON.stringify({...record,intervals:undefined}));
}
