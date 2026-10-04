import fs from 'node:fs';
import {createHash} from 'node:crypto';
import {createBankMachine} from './run.mjs';
import {measureCapacity} from './capacity.mjs';
import {instrumentMachine} from './measurement.mjs';
import {checkBankOwnership} from '../shared/bank-inspect.mjs';
import {runSource} from '../../build/m20/tools.mjs';
const hash=b=>createHash('sha256').update(b).digest('hex');
const imageText=fs.readFileSync(process.env.BANK_IMAGE_PATH??'build/bank/runtime/image.json'),image=JSON.parse(imageText);
const sources=[
 ['expression','my $a=2;my $b=3;print $a+$b;'],
 ['sort-64','my @a=('+Array.from({length:64},(_,i)=>64-i).join(',')+');print join(",",sort {$a<=>$b} @a);'],
 ['constants-200','print '+Array(200).fill('1').join('+')+';'],
 ['string-update','my $s="abc";my $i=0;while($i<10){substr($s,1,1)="x";$i++;}print $s;'],
 ['closure-repeat','sub f{my $n=0;return sub{++$n}}my $c=f();my $i=0;while($i<10){print $c->();$i++;}'],
 ['source-65537','#'+'x'.repeat(65527)+'\nprint 7;'],
 ['pv-65537','my $s="'+'a'.repeat(65537)+'";print $s;'],
];
if(Buffer.byteLength(sources[5][1])!==65537)throw Error('Large source length');
const requested=process.argv[2]?.split(','),selected=requested?sources.filter(([n])=>requested.includes(n)):sources;
if(!selected.length||requested&&selected.length!==new Set(requested).size)throw Error('Unknown input');
const output=process.argv[3]??'build/bank/b7/performance.json',results=[];
const bytes=b=>({bytes:b.length,sha256:hash(Buffer.from(b)),preview:Buffer.from(b).subarray(0,256).toString()});
for(const [name,source] of selected){
 const oldStart=performance.now();let old,baseline;
 try{old=runSource(source,{maxTstates:1000000000,traceLimit:0});}
 catch(error){
  if(Buffer.byteLength(source)<=65535||error.message!=='Source length exceeds the 16-bit input protocol')throw error;
  baseline={available:false,rejectedBeforeExecution:true,error:error.message,sourceBytes:Buffer.byteLength(source),wallMilliseconds:performance.now()-oldStart};
 }
 if(old)baseline={stdout:bytes(old.stdout),stderr:bytes(old.stderr),exitCode:old.exitCode,termination:old.termination,tstates:old.state.tstates,phases:old.phases,wallMilliseconds:performance.now()-oldStart};
 const phases=[];const m=createBankMachine(image,source,{name:'case.pl',maxTstates:20000000000,traceLimit:0,
  observePhase:e=>phases.push({...e,...probe.sample(),capacity:measureCapacity(m.memory,image.kernel.symbols)})});
 const probe=instrumentMachine(m,image),start=performance.now();m.run();const wallMilliseconds=performance.now()-start;
 const ownership=m.exitCode===0?checkBankOwnership(m.memory,image.kernel.symbols,{machineRoots:true}).problems:[];
 const row={name,source,sourceBytes:Buffer.byteLength(source),sourceSha256:hash(source),...probe.sample(),wallMilliseconds,
  stdout:bytes(m.stdout),stderr:bytes(m.stderr),exitCode:m.exitCode,termination:m.termination,fault:m.fault,ownership,phases,baseline};
 results.push(row);fs.writeFileSync(output,JSON.stringify({imageSha256:hash(imageText),node:process.version,hostTiming:'Instrumentation enabled; concurrent acceptance jobs may run. Descriptive elapsed time, not an isolated CPU benchmark.',transferDefinition:'Completed writes in the Z80 buffer copy/fill backend; counts each payload byte once, excludes directory/record copies and comparison reads. memoryWriteBytes counts all completed memory writes including stack and metadata.',results},null,2)+'\n');
 console.log(JSON.stringify({name,tstates:row.tstates,wallMilliseconds,exitCode:m.exitCode,fault:m.fault,ownership}));
 if(m.termination!=='normal'||m.fault||ownership.length)process.exitCode=1;
}
