import fs from 'node:fs';
import {createHash} from 'node:crypto';
import {createBankMachine} from './run.mjs';
import {inspectBankRecords,readU32} from '../shared/bank-inspect.mjs';
import {runSource} from '../../build/m20/tools.mjs';
const imageText=fs.readFileSync(process.env.BANK_IMAGE??'build/bank/runtime/image.json','utf8'),image=JSON.parse(imageText),s=image.kernel.symbols;
const sources=[
 ['expression','my $a=2;my $b=3;print $a+$b;'],
 ['sort-64','my @a=('+Array.from({length:64},(_,i)=>64-i).join(',')+');print join(",",sort {$a<=>$b} @a);'],
 ['constants-200','print '+Array(200).fill('1').join('+')+';'],
 ['string-update','my $s="abc";my $i=0;while($i<10){substr($s,1,1)="x";$i++;}print $s;'],
 ['closure-repeat','sub f{my $n=0;return sub{++$n}}my $c=f();my $i=0;while($i<10){print $c->();$i++;}'],
];
for(const count of [10,100,1000])sources.push(['argument-repeat-'+count,`sub f{$_[0]++;return ($_[0], 'a'.'b');}my $i=0;my $n=0;while($i<${count}){my @a=f($n);$i++;}print $n;`]);
const requested=process.argv[2]?.split(',');
const selected=requested?sources.filter(([n])=>requested.includes(n)):sources;
if(!selected.length||requested&&selected.length!==new Set(requested).size)throw Error('Unknown measurement');
const output=process.argv[3]??'build/bank/runtime-cost.json',results=[],hash=b=>createHash('sha256').update(b).digest('hex');
function usage(memory){const v=inspectBankRecords(memory,s),u32=readU32;
 const namespaces=Object.fromEntries([...v.all].map(([name,records])=>[name,{objects:records.size,recordBytes:[...records.values()].reduce((n,r)=>n+r.bytes.length,0)}]));
 const buffers=[...v.all.get('BF').values()].map(r=>({id:r.id,length:u32(r.bytes,4),capacity:u32(r.bytes,8),physicalPages:u32(r.bytes,16),small:!!(r.bytes[20]&1)}));
 const vectors=[...v.all.get('VC').values()].map(r=>({id:r.id,length:u32(r.bytes),capacity:u32(r.bytes,4),width:r.bytes[12]|r.bytes[13]<<8}));
 return {namespaces,bufferBytes:buffers.reduce((n,b)=>n+b.length,0),buffers,vectors};
}
for(const [name,source] of selected){
 const baseline=runSource(source,{maxTstates:1_000_000_000,traceLimit:0});
 let minimumFree=239,loaded=false;const boundaries=[],start=performance.now();
 const machine=createBankMachine(image,source,{name:'case.pl',maxTstates:20_000_000_000,traceLimit:0,
  observeBus:e=>{if(e.kind==='memory-write'&&e.page===14&&e.offset===(s.MM_FREE_COUNT+1&4095)){
   const free=machine.memory.read(s.MM_FREE_COUNT)|machine.memory.read(s.MM_FREE_COUNT+1)<<8;
   if(loaded||free===239){loaded=true;minimumFree=Math.min(minimumFree,free);}
  }else if(e.kind==='io-write'&&e.port===0xf5){boundaries.push({phase:e.value,tstates:e.tstates,bankWrites:machine.bankWrites,memoryWrites:machine.memoryWrites,freePages:machine.memory.read(s.MM_FREE_COUNT)|machine.memory.read(s.MM_FREE_COUNT+1)<<8,usage:usage(machine.memory)});}}
 });
 machine.run();
 const r={name,source,sourceBytes:Buffer.byteLength(source),sourceSha256:hash(source),wallMilliseconds:performance.now()-start,
 stdout:Buffer.from(machine.stdout).toString(),stderr:Buffer.from(machine.stderr).toString(),exitCode:machine.exitCode,termination:machine.termination,fault:machine.fault,
 tstates:machine.cpu.getState().tstates,bankWrites:machine.bankWrites,memoryWrites:machine.memoryWrites,cpuStack:65534-machine.minSp,minimumFreePages:minimumFree,peakDynamicRamBytes:(239-minimumFree)*4096,boundaries,
 baseline:{stdout:baseline.stdout.toString(),stderr:baseline.stderr.toString(),exitCode:baseline.exitCode,termination:baseline.termination,tstates:baseline.state.tstates,phases:baseline.phases}};
 results.push(r);fs.writeFileSync(output,JSON.stringify({imageSha256:hash(imageText),results},null,2)+'\n');console.log(JSON.stringify({...r,boundaries:r.boundaries.map(({usage,...b})=>b)}));
 if(machine.exitCode!==0||machine.fault)process.exitCode=1;
}
