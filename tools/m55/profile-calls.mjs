// Count ROM calls through the public bus; the CPU and Perl image are unchanged.
import fs from 'node:fs';
import {createHash} from 'node:crypto';
import {PerlComputer,loadBankImage,ByteInput,encodeSources} from '../../build/bank/tools.mjs';
const [imagePath,output,code]=process.argv.slice(2);
if(!code)throw Error('image, output and Perl source are required');
const imageBytes=fs.readFileSync(imagePath),image=JSON.parse(imageBytes),gate=image.symbols.BANK_CALL_KNOWN;
const names=new Map(Object.entries(image.kernel.symbols).map(([n,a])=>[`${image.kernel.symbolPages[n]}:${a}`,n]));
const counts={};let m,last=-2;
m=new PerlComputer({memory:loadBankImage(image,{ramPages:256}),input:new ByteInput(encodeSources([{name:'case.pl',bytes:Buffer.from(code)}])),maxTstates:400000000,traceLimit:0,
 observeBus:e=>{
  if(e.kind!=='memory-read'||!m.pins.m1||e.address!==gate||e.page!==0x8000)return;
  const duplicate=e.tstates===last+1||e.tstates===last;last=e.tstates;if(duplicate)return;
  const sp=m.cpu.getState().registers.sp,ret=m.memory.peekCpu(sp,2),args=m.memory.peekCpu(ret[0]+256*ret[1],4);
  const name=names.get(`${0x8000+args[0]}:${args[2]+256*args[3]}`)??'unknown';
  const phase=m.phase;(counts[phase]??={})[name]=(counts[phase][name]??0)+1;
 }});
m.run();const result={imageSha256:createHash('sha256').update(imageBytes).digest('hex'),code,tstates:m.cpu.getState().tstates,exit:m.exitCode,termination:m.termination,stdout:Buffer.from(m.stdout).toString(),stderr:Buffer.from(m.stderr).toString(),counts:Object.fromEntries(Object.entries(counts).map(([p,c])=>[p,Object.entries(c).sort((a,b)=>b[1]-a[1])]))};
fs.writeFileSync(output,JSON.stringify(result,null,2)+'\n');
if(result.exit!==0)throw Error(JSON.stringify({...result,counts:undefined}));
