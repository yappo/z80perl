import fs from 'node:fs';
import {createHash} from 'node:crypto';
import {assembleSource} from '../../build/bank/tools.mjs';
import {createBankMachine} from './run.mjs';
const directory=process.env.BANK_IMAGE_DIRECTORY??'build/bank/runtime';
const selectedPhase=Number(process.env.BANK_PROFILE_PHASE??3);
if(!Number.isInteger(selectedPhase)||selectedPhase<0||selectedPhase>255)throw Error('Invalid profile phase');
const imageText=fs.readFileSync(directory+'/image.json','utf8'),image=JSON.parse(imageText),files=new Map(),labels=new Map();
for(const [i,section] of image.kernel.sections.entries()){
 const source=fs.readFileSync(`${directory}/kernel-${i}.asm`,'utf8'),lines=source.split('\n'),byLine=[];let origin='local I/O helper';
 for(const line of lines){const match=line.match(/^; runtime\/bank\/([^:]+):/);if(match)origin=match[1];if(i>0&&line.trim()==='mm_map5:')origin='page-allocator.inc (local I/O)';byLine.push(origin);}
 const compiled=assembleSource(source,`runtime/bank/kernel-${i}.asm`);
 const symbols=compiled.symbols.filter(s=>s.kind==='label').sort((a,b)=>a.value-b.value);let cursor=0;
 for(const row of compiled.listing){while(cursor+1<symbols.length&&symbols[cursor+1].value<=row.address)cursor++;for(let at=row.address;at<row.address+row.bytes.length;at++)labels.set(section.firstPage*4096+at-section.origin,symbols[cursor]?.name??'unknown');}
 for(const row of compiled.listing)for(let at=row.address;at<row.address+row.bytes.length;at++)files.set(section.firstPage*4096+at-section.origin,byLine[row.line-1]);
}
const source=process.argv[2]??'my $a=2;my $b=3;print $a+$b;',counts=new Map(),labelCounts=new Map();let previousLabel="machine entry";let active=false,last=0,previous='',lastFetch=-2;
const flush=time=>{if(active){counts.set(previous,(counts.get(previous)??0)+time-last);labelCounts.set(previousLabel,(labelCounts.get(previousLabel)??0)+time-last);last=time;}};
const machine=createBankMachine(image,source,{name:'case.pl',maxTstates:1_000_000_000,traceLimit:0,observeBus:e=>{
 if(e.kind==='io-write'&&e.port===0xf5){if(e.value===selectedPhase){active=true;last=e.tstates;previous='machine-entry.inc';}else if(active){flush(e.tstates);active=false;}}
 if(active&&e.kind==='memory-read'&&machine.pins.m1&&!machine.pins.rfsh){
  const first=e.tstates!==lastFetch+1;lastFetch=e.tstates;
  if(first){flush(e.tstates);previous=files.get(e.page*4096+e.offset)??(e.page<0x8002?'resident gateway':'unknown');previousLabel=labels.get(e.page*4096+e.offset)??(e.page<0x8002?'resident gateway':'unknown');}
 }
}});machine.run();if(active)flush(machine.cpu.getState().tstates);
const entries=[...counts].map(([file,tstates])=>({file,tstates})).sort((a,b)=>b.tstates-a.tstates),total=entries.reduce((n,r)=>n+r.tstates,0);
const output={imageSha256:createHash('sha256').update(imageText).digest('hex'),source,sourceSha256:createHash('sha256').update(source).digest('hex'),exitCode:machine.exitCode,termination:machine.termination,fault:machine.fault,tstates:machine.cpu.getState().tstates,phase:selectedPhase,phaseTstates:total,labels:[...labelCounts].map(([label,tstates])=>({label,tstates})).sort((a,b)=>b.tstates-a.tstates),entries:entries.map(r=>({...r,percent:r.tstates/total*100}))};
fs.writeFileSync(process.argv[3]??'build/bank/runtime-profile.json',JSON.stringify(output,null,2)+'\n');console.log(output);if(machine.exitCode!==0)process.exitCode=1;
