import fs from 'node:fs';
import {createHash} from 'node:crypto';
import {performance} from 'node:perf_hooks';
import {assembleSource,loadBankImage,PerlComputer} from '../../build/bank/tools.mjs';
const image=JSON.parse(fs.readFileSync('build/bank/runtime/image.json')),k=image.kernel.symbols;
const call=name=>`CALL ${image.symbols.BANK_CALL}\nDW ${image.kernel.entryPages[name]},${image.kernel.entries[name]}`;
const set=(a,n)=>`LD HL,${n%65536}\nLD (${a}),HL\nLD HL,${Math.floor(n/65536)}\nLD (${a+2}),HL`;
const key=n=>`LD HL,${n%65536}\nLD DE,${Math.floor(n/65536)}`;
const phase=n=>`LD A,${n}\nOUT (0xF5),A`;
const word=(m,a)=>m.read(a)|m.read(a+1)<<8;
const sha=b=>createHash('sha256').update(b).digest('hex');
export function measure(length,pages=256){
  const source=`ORG 0x4000\nDI\nLD SP,0xFFFE\nXOR A\nLD (0xF000),A
LD HL,(${image.bootProfile.cpuAddress+8})\n${call('mm_init')}\nJP C,failed
${call('mm_small_init')}\n${call('buf_init')}\n${phase(1)}
${key(length)}\n${call('buf_new')}\nJP C,failed\nLD (0xE800),HL\nLD (0xE802),DE\nLD (${k.BF_SRC_ID}),HL\nLD (${k.BF_SRC_ID+2}),DE
${key(length)}\n${call('buf_new')}\nJP C,failed\nLD (0xE804),HL\nLD (0xE806),DE\n${phase(2)}
LD HL,(0xE800)\nLD DE,(0xE802)\nLD (${k.BF_DST_ID}),HL\nLD (${k.BF_DST_ID+2}),DE
${set(k.BF_DST_POS,0)}\n${set(k.BF_COUNT,length)}\nLD A,0x6B\nLD (${k.BF_FILL}),A
${call('buf_fill')}\nJP C,failed\n${phase(3)}
LD HL,(0xE804)\nLD DE,(0xE806)\nLD (${k.BF_DST_ID}),HL\nLD (${k.BF_DST_ID+2}),DE
${set(k.BF_SRC_POS,0)}\n${call('buf_copy')}\nJP C,failed\n${phase(4)}
LD HL,(0xE800)\nLD DE,(0xE802)\n${call('buf_release')}\nJP C,failed
LD HL,(0xE804)\nLD DE,(0xE806)\n${call('buf_release')}\nJP C,failed\n${phase(5)}
XOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A\nHALT`;
  const memory=loadBankImage(image,{ramPages:pages}),assembled=assembleSource(source,'runtime/bank/measure.asm');
  for(const row of assembled.listing)for(let i=0;i<row.bytes.length;i++)memory.load(4,(row.address+i)&4095,Uint8Array.of(row.bytes[i]));
  const marks=[];let machine;
  const start=performance.now();
  machine=new PerlComputer({memory,entry:0x4000,traceLimit:0,maxTstates:100_000_000,observeBus:e=>{
    if(e.kind==='io-write'&&e.port===0xf5){
      const classes=[];
      for(let c=0;c<7;c++){
        let page=word(memory,k.SM_HEADS+c*2),pages=0,records=0;
        while(page!==65535){const h=memory.peekPhysical(page,0,8);pages++;records+=h[4]|h[5]<<8;page=h[0]|h[1]<<8;}
        if(pages)classes.push({width:16<<c,pages,records});
      }
      marks.push({phase:e.value,tstates:e.tstates,bankWrites:machine.bankWrites,freePages:word(memory,k.MM_FREE_COUNT),classes});
    }
  }});
  machine.run();
  const result={length,ramPages:pages,wallMilliseconds:performance.now()-start,exitCode:machine.exitCode,fault:machine.fault,
    tstates:machine.cpu.getState().tstates,bankWrites:machine.bankWrites,cpuStackBytes:65534-machine.minSp,marks,
    after:{freePages:word(memory,k.MM_FREE_COUNT),mapping:memory.mapping}};
  return {source,result};
}
if(process.argv[1]?.endsWith('/measure-b3.mjs')){
  const output=process.argv[2]??'build/bank/b3-measurements';
  fs.mkdirSync(output,{recursive:true});
  const results=[];
  for(const [length,pages] of [[4097,256],[65537,256],[65537,512],[65537,55],[65537,56]]){
    const {source,result}=measure(length,pages);results.push(result);fs.writeFileSync(`${output}/probe-${length}-${pages}.asm`,source+'\n');
  }
  const files=[...fs.readdirSync('runtime/bank').filter(n=>/^(memory-abi|page-allocator|small-allocator|id-directory|buffer)\.inc$/.test(n)).map(n=>'runtime/bank/'+n),
    ...fs.readdirSync('tests/bank-b3').map(n=>'tests/bank-b3/'+n),'tools/bank/link-kernel.mjs','tools/bank/measure-b3.mjs','tools/bank/build.mjs','package.json'];
  const report={phase:'B3',kernel:image.kernel,results,sourceSha256:Object.fromEntries(files.map(f=>[f,sha(fs.readFileSync(f))])),
    pages:image.pages.map(p=>({id:p.id,sha256:sha(Uint8Array.from(p.bytes))}))};
  fs.writeFileSync(`${output}/measurements.json`,JSON.stringify(report,null,2)+'\n');
  console.log(JSON.stringify(results.map(r=>({length:r.length,pages:r.ramPages,exit:r.exitCode,tstates:r.tstates,stack:r.cpuStackBytes,marks:r.marks})),null,2));
}
