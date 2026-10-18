import test from 'node:test';
import assert from 'node:assert/strict';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
const bytes=n=>Array.from({length:8},(_,i)=>Number((BigInt(n)>>BigInt(i*8))&255n)).concat(0);
for(const a of [-32768,-1,0,1,32767])for(const b of [-32768,-1,0,1,32767])test(`M39 compact signed comparison ${a}/${b}`,()=>{
 const f=kernelFixture(`LD HL,a\nLD DE,N39_A\nLD BC,9\nLDIR\nLD HL,b\nLD DE,N39_B\nLD BC,9\nLDIR\nCALL n39_compare\nLD A,C\nLD (0xE800),A\nXOR A\nOUT (0xF2),A\nHALT\na:\nDB ${bytes(a)}\nb:\nDB ${bytes(b)}`);
 f.machine.run();assert.equal(f.machine.exitCode,0);assert.equal(f.memory.read(0xE800),a===b?0:a<b?1:2);
});
for(const size of [8,255,256,257,511,512])test('M39 decimal width growth '+size,()=>{
 const f=kernelFixture(`LD HL,128\nCALL mm_init\nCALL b39_begin\nJP C,failed\nLD HL,${size}\nLD (B39_SIZE),HL\nLD A,128\nLD (B39_N+${size-1}),A\nLD HL,B39_N\nCALL b39_left\nLD A,0\nADC A,0\nLD (0xE800),A\nLD HL,(B39_SIZE)\nLD (0xE801),HL\nLD HL,B39_N\nLD DE,0xE810\nLD BC,512\nLDIR\nCALL b39_end\nJP C,failed\nXOR A\nfailed:\nOUT (0xF2),A\nHALT`);
 f.machine.run();assert.equal(f.machine.exitCode,0);assert.equal(f.memory.read(0xE800),size===512?1:0);assert.equal(f.memory.read(0xE801)+256*f.memory.read(0xE802),Math.min(512,size+1));
 const wanted=new Uint8Array(512);if(size<512)wanted[size]=1;assert.deepEqual(f.memory.peekCpu(0xE810,512),wanted);assert.equal(f.memory.mapping[13],13);
});
