// Sample the public PC and mapping without changing the CPU or Z80 image.
// Counts estimate where time is spent; full-run T-states remain exact.
import fs from 'node:fs';
import path from 'node:path';
import {pathToFileURL} from 'node:url';
import {createHash} from 'node:crypto';
const [directory='build/m53-optimization/baseline/runtime', output='build/m53-optimization/profile.json', code='print "foo\\n";']=process.argv.slice(2);
const {PerlComputer,loadBankImage,ByteInput,encodeSources}=await import(pathToFileURL(path.resolve(directory,'../tools.mjs')));
const text=fs.readFileSync(directory+'/image.json','utf8'), image=JSON.parse(text);
const locations=new Map();
// The fixed ROM gate is outside kernel.sections. Without its labels, samples
// below the first kernel label were incorrectly attributed to MM_MAP5.
for(const match of fs.readFileSync(directory+'/resident.asm','utf8').matchAll(/^(\w+):/gm)){
 const name=match[1].toUpperCase(),address=image.symbols[name];
 if(Number.isInteger(address))locations.set(0x8000*4096+address,{name,file:'gateway.inc'});
}
for(let i=0;i<image.kernel.sections.length;i++){
 const section=image.kernel.sections[i],origins=new Map();let origin='bank helpers';
 for(const line of fs.readFileSync(`${directory}/kernel-${i}.asm`,'utf8').split('\n')){
  const file=line.match(/^; runtime\/bank\/([^:]+):/);if(file)origin=file[1];
  const label=line.match(/^([a-zA-Z_][\w]*):/);if(label)origins.set(label[1].toUpperCase(),origin);
 }
 for(const [name,address] of Object.entries(section.codeSymbols)){
  const physical=section.firstPage*4096+address-section.origin;
  const file=/^(MM_MAP5|MM_GET5|KERNEL_)/.test(name)?'bank helpers':origins.get(name)??'bank helpers';
  locations.set(physical,{name,file});
 }
}
const ordered=[...locations].sort((a,b)=>a[0]-b[0]);
const files={},labels={};let seed=1,parse=false;
const machine=new PerlComputer({memory:loadBankImage(image,{ramPages:256}),input:new ByteInput(encodeSources([{name:'case.pl',bytes:Buffer.from(code)}])),maxTstates:500000000,traceLimit:0,observePhase:e=>{if(e.phase===1)parse=true;}});
const started=performance.now();
while(!machine.done){
 seed=(Math.imul(seed,1664525)+1013904223)>>>0;
 const ticks=machine.advance(701+seed%601), state=machine.cpu.getState(), at=machine.memory.locate(state.registers.pc);
 const physical=at.page*4096+at.offset;
 let lo=0,hi=ordered.length;
 while(lo<hi){const mid=(lo+hi)>>>1;if(ordered[mid][0]<=physical)lo=mid+1;else hi=mid;}
 const row=ordered[Math.max(0,lo-1)]?.[1]??{name:'unknown',file:'unknown'};
 const phase=!parse?'startup':String(machine.phase);
 (files[phase]??={})[row.file]=((files[phase]??{})[row.file]??0)+ticks;
 (labels[phase]??={})[row.name]=((labels[phase]??{})[row.name]??0)+ticks;
}
const sorted=o=>Object.fromEntries(Object.entries(o).map(([phase,counts])=>[phase,Object.entries(counts).sort((a,b)=>b[1]-a[1])]));
const result={image:createHash('sha256').update(text).digest('hex'),code,tstates:machine.cpu.getState().tstates,exit:machine.exitCode,fault:machine.fault,termination:machine.termination,stdout:Buffer.from(machine.stdout).toString(),stderr:Buffer.from(machine.stderr).toString(),wallMs:performance.now()-started,phases:machine.phases,files:sorted(files),labels:sorted(labels)};
fs.writeFileSync(output,JSON.stringify(result,null,2)+'\n');
console.log(JSON.stringify({...result,labels:undefined},null,2));
if(result.exit!==0)process.exitCode=1;
