import test from 'node:test';
import assert from 'node:assert/strict';
import path from 'node:path';
import {pathToFileURL} from 'node:url';
const {PerlComputer,MemoryController,standardMemoryProfile,assembleSource}=await import(pathToFileURL(path.resolve(process.env.BANK_HOST_TOOLS??'build/bank/tools.mjs')));
function pair(bytes,maxTstates=1000){
 const make=()=>{const memory=new MemoryController(standardMemoryProfile(32));memory.load(0x8000,0,Uint8Array.from(bytes));return new PerlComputer({memory,maxTstates,traceLimit:32});};
 const normal=make(),reference=make();reference.advance=reference.advanceObserved.bind(reference);return {normal,reference};
}
function compare(p){assert.deepEqual(p.normal.result(),p.reference.result());assert.deepEqual(p.normal.memory.snapshot(),p.reference.memory.snapshot());assert.deepEqual(p.normal.writes,p.reference.writes);}
function code(source){const a=assembleSource('ORG 0\n'+source),bytes=[];for(const r of a.listing)for(let i=0;i<r.bytes.length;i++)bytes[r.address+i]=r.bytes[i];return bytes;}
for(const prefix of [[],[0xdd],[0xfd],[0xcb],[0xed],[0xdd,0xcb,0],[0xfd,0xcb,0]])test(`state sampling matches every opcode after ${prefix.map(x=>x.toString(16)).join(' ')||'no prefix'}`,()=>{
 for(let op=0;op<256;op++){
  const p=pair([...prefix,op,0x76,0,0xf0,0,0,0,0x76],256);
  for(const m of Object.values(p)){const s=m.cpu.getState();s.registers.sp=0xf001;s.registers.h=0xe0;s.registers.l=0x80;s.registers.ix=0xe080;s.registers.iy=0xe080;m.cpu.loadState(s);m.clearObservation();m.run();}
  try{compare(p);}catch(e){e.message=`opcode ${op.toString(16)}: ${e.message}`;throw e;}
 }
});
for(const sp of [0,0xefff,0xf000,0xf001,0xfffe,0xffff])for(const operation of ['PUSH HL\nPOP DE','POP HL\nPUSH DE','INC SP\nDEC SP'])test(`sampling preserves intermediate SP ${sp.toString(16)} for ${operation}`,()=>{
 const p=pair(code(`LD SP,${sp}\nLD HL,19\n${operation}\nXOR A\nOUT (0xF2),A\nHALT`));p.normal.run();p.reference.run();compare(p);
});
for(const slice of [1,2,3,10,100,1000])test(`sampling preserves all observation for slice ${slice}`,()=>{
 const p=pair(code('DI\nLD SP,0xFFFE\nLD A,27\nOUT (0x8C),A\nIN A,(0x8C)\nLD (0x6000),A\nOUT (0xF0),A\nOUT (0xF1),A\nOUT (0xF3),A\nXOR A\nOUT (0xF4),A\nOUT (0xF2),A\nHALT'));
 while(!p.normal.done)p.normal.advance(slice);p.reference.run();compare(p);
});
test('sampling resumes at instruction boundaries without adding transient state to snapshots',()=>{
 const p=pair(code('DI\nLD SP,0xFFFE\nLD HL,10\nPUSH HL\nPOP DE\nXOR A\nOUT (0xF2),A\nHALT'));
 const saves=[];while(!p.normal.done){const s=p.normal.cpu.getState();if(!s.queueDepth&&!s.halted)saves.push(p.normal.snapshot());p.normal.advance(1);}
 p.reference.run();compare(p);for(const save of saves){const resumed=PerlComputer.restore(save);resumed.run();assert.deepEqual(resumed.result(),p.reference.result());}
});
test('sampling reduces state copies while preserving CPU state and timeout',()=>{
 const p=pair(code('LD SP,0xF001\nloop: INC HL\nJP loop'),10000),counts={normal:0,reference:0};
 for(const [name,m] of Object.entries(p)){const read=m.cpu.getState.bind(m.cpu);m.cpu.getState=()=>{counts[name]++;return read();};m.run();}
 compare(p);assert.ok(counts.normal<counts.reference*0.7,JSON.stringify(counts));
});
