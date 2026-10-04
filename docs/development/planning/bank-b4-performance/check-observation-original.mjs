import fs from 'node:fs';import assert from 'node:assert/strict';import {createHash} from 'node:crypto';
import * as before from './tools-before-observation.mjs';import * as after from './tools.mjs';
const source=`ORG 0\nDI\nLD SP,0xFFFE\nLD BC,20000
loop:\nPUSH BC\nLD A,20\nOUT (0x8A),A\nXOR A\nOUT (0x8B),A
IN A,(0xE0)\nLD (0x5000),A\nOUT (0xF0),A\nOUT (0xF3),A\nOUT (0xF4),A
POP BC\nDEC BC\nLD A,B\nOR C\nJR NZ,loop\nXOR A\nOUT (0xF2),A\nHALT`;
const results=[];
for(const limit of [0,3,4096])for(const observer of [false,true]){
 const runs=[];
 for(const api of [before,after]){
  const im=api.assembleSource(source,'observe-probe.asm'),memory=new api.MemoryController(),digest=createHash('sha256');
  for(const row of im.listing)memory.load(0x8000,row.address,Uint8Array.from(row.bytes));
  const m=new api.PerlComputer({memory,input:new api.ByteInput(Uint8Array.from({length:20000},(_,i)=>i&255)),traceLimit:limit,observeBus:observer?e=>digest.update(JSON.stringify(e)):null});
  const start=performance.now();m.run();runs.push({milliseconds:performance.now()-start,result:m.result(),writes:m.writes,input:m.input.position,ram:memory.peekPhysical(20),events:digest.digest('hex')});
 }
 const {milliseconds:oldTime,...old}=runs[0],{milliseconds:newTime,...now}=runs[1];assert.deepEqual(now,old);
 results.push({traceLimit:limit,observer,tstates:now.result.state.tstates,beforeMilliseconds:oldTime,afterMilliseconds:newTime,eventSha256:now.events});
}
fs.writeFileSync('build/bank/observation-equivalence.json',JSON.stringify(results,null,2)+'\n');console.log(results);
