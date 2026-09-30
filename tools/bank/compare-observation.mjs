import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import {pathToFileURL} from 'node:url';
import {createHash} from 'node:crypto';
import {build} from 'esbuild';

const previous=process.argv[2]??'docs/development/planning/bank-b4-performance/perl-computer-before-observation.mjs';
const destination=process.argv[3]??'build/bank/observation-equivalence.json';
const source=`ORG 0
DI
LD SP,0xFFFE
LD BC,20000
loop:
PUSH BC
LD A,20
OUT (0x8A),A
XOR A
OUT (0x8B),A
IN A,(0xE0)
LD (0x5000),A
OUT (0xF0),A
OUT (0xF3),A
OUT (0xF4),A
POP BC
DEC BC
LD A,B
OR C
JR NZ,loop
XOR A
OUT (0xF2),A
HALT`;
const temporary=fs.mkdtempSync(path.resolve('build/bank/observer-'));
const sha=b=>createHash('sha256').update(b).digest('hex');
try{
 const apis=[];
 for(const variant of ['before','after']){
  const outfile=temporary+'/'+variant+'.mjs';
  await build({entryPoints:['tools/bank/index.mjs'],bundle:true,platform:'node',format:'esm',target:'node22',outfile,
   plugins:variant==='before'?[{name:'saved-machine-source',setup(builder){
    builder.onLoad({filter:/[/\\]perl-computer\.mjs$/},()=>({contents:fs.readFileSync(previous,'utf8'),loader:'js',resolveDir:path.resolve('tools/shared')}));
   }}]:[]});
  apis.push(await import(pathToFileURL(outfile).href));
 }
 const results=[];
 for(const traceLimit of [0,3,4096])for(const observer of [false,true]){
  const runs=[];
  for(const api of apis){
   const im=api.assembleSource(source,'observe-probe.asm'),memory=new api.MemoryController(),digest=createHash('sha256');
   for(const row of im.listing)memory.load(0x8000,row.address,Uint8Array.from(row.bytes));
   const m=new api.PerlComputer({memory,input:new api.ByteInput(Uint8Array.from({length:20000},(_,i)=>i&255)),traceLimit,
    observeBus:observer?e=>digest.update(JSON.stringify(e)):null});
   const start=performance.now();m.run();
   runs.push({milliseconds:performance.now()-start,result:m.result(),writes:m.writes,input:m.input.position,
    memory:memory.snapshot(),events:digest.digest('hex')});
  }
  const {milliseconds:beforeMilliseconds,...before}=runs[0],{milliseconds:afterMilliseconds,...after}=runs[1];
  assert.deepEqual(after,before);
  results.push({traceLimit,observer,tstates:after.result.state.tstates,beforeMilliseconds,afterMilliseconds,eventSha256:after.events});
 }
 fs.writeFileSync(destination,JSON.stringify({beforeSha256:sha(fs.readFileSync(previous)),
  afterSha256:sha(fs.readFileSync('tools/shared/perl-computer.mjs')),source,results},null,2)+'\n');
 console.log(`Observer equivalence: ${results.length} cases passed`);
}finally{fs.rmSync(temporary,{recursive:true});}
