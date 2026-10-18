// Recover OP kinds from an identical compile, then annotate the recorded OP
// timestamps. Stop before execution; assert the original phase-3 timestamp.
import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
import {PerlComputer,loadBankImage,ByteInput,encodeSources} from '../../build/bank/tools.mjs';
import {inspectBankRecords} from '../shared/bank-inspect.mjs';
const dir='build/m39/numeric-cost';
const targets={copy:57,add:7,subtract:8,multiply:9,'divide-exact':10,increment:13,decrement:14,
  compare:21,shift:119,'bit-and':115,stringify:27,'array-index':51,
  'wide-copy':57,'wide-add':7,'wide-multiply':9,'wide-stringify':27,'wide-increment':13,
  'nv-add':7,'nv-multiply':9,'nv-divide':10,'nv-stringify':27,
  'parse-integer-pv':7,'parse-fraction-pv':7,'uv-add':7,'overflow-add':7,'negative-add':7};
const selected=process.argv.slice(2);
for(const filename of fs.readdirSync(dir).filter(f=>/-16-m3[89]\.json$/.test(f))) {
  const r=JSON.parse(fs.readFileSync(path.join(dir,filename)));
  if(!(r.case.id in targets)&&!['empty','print-one'].includes(r.case.id))continue;
  if(selected.length&&!selected.includes(r.case.id))continue;
  const output=path.join(dir,filename.replace('.json','.ops.json'));
  if(fs.existsSync(output)){
    const old=JSON.parse(fs.readFileSync(output));
    assert.equal(old.hash,r.hash);assert.equal(old.targetKind,targets[r.case.id]);
    assert.equal(old.phases.at(-1).tstates,r.samples.find(e=>e.phase===3).tstates);
    console.log('saved',filename);continue;
  }
  const file=r.image==='m38'?'build/m38/reproduction/image.json':'build/m39/final/image.json';
  const bytes=fs.readFileSync(file);assert.equal(createHash('sha256').update(bytes).digest('hex'),r.hash);
  const image=JSON.parse(bytes),s=image.kernel.symbols;let m;
  const phases=[];
  m=new PerlComputer({memory:loadBankImage(image,{ramPages:256}),
    input:new ByteInput(encodeSources([{name:'case.pl',bytes:Buffer.from(r.case.code)}])),
    maxTstates:150_000_000,traceLimit:0,observePhase:e=>{
      const b=m.memory.peekCpu(s.MM_FREE_COUNT,2),next=m.memory.peekCpu(s.V32_NAMESPACE+4,4);
      phases.push({...e,freePages:b[0]+b[1]*256,nextSvId:new DataView(next.buffer,next.byteOffset,4).getUint32(0,true)});if(e.phase===3)m.stop();
    }});
  m.run();assert.equal(phases.at(-1).phase,3);
  assert.equal(phases.at(-1).tstates,r.samples.find(e=>e.phase===3).tstates);
  const {all}=inspectBankRecords(m.memory,s);
  const kinds=Object.fromEntries([...all.get('O32')].map(([id,x])=>[id,x.bytes[0]+256*x.bytes[1]]));
  // Never include the final OP-to-exit interval, or startup/compilation.
  const groups=new Map();
  for(let i=0;i+1<r.trace.length;i++){
    const t=r.trace[i],cost=r.trace[i+1].tstates-t.tstates;
    assert.ok(kinds[t.id],`Missing OP ${t.id}`);
    if(!groups.has(t.id))groups.set(t.id,{id:t.id,kind:kinds[t.id],costs:[]});
    groups.get(t.id).costs.push(cost);
  }
  const ops=[...groups.values()].map(g=>({...g,count:g.costs.length,
    mean:g.costs.reduce((a,b)=>a+b,0)/g.costs.length,min:Math.min(...g.costs),max:Math.max(...g.costs)}));
  const matching=ops.filter(x=>x.kind===targets[r.case.id]&&x.count===r.case.n);
  // INC/DEC can also include the control variable. Preserve every candidate;
  // the first matching node is the body, before the loop-control increment.
  if(r.case.id in targets)assert.ok(matching.length,JSON.stringify({id:r.case.id,ops}));
  const result={source:filename,hash:r.hash,phases,targetKind:targets[r.case.id],matching,ops};
  fs.writeFileSync(output,JSON.stringify(result,null,2)+'\n');
  console.log(JSON.stringify({case:r.case.id,version:r.image,matching:matching.map(x=>({id:x.id,kind:x.kind,mean:x.mean}))}));
}
