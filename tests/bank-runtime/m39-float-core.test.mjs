import test from 'node:test';
import assert from 'node:assert/strict';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
const bytes=n=>{const b=Buffer.alloc(8);b.writeDoubleLE(n);return [...b];};
function probe(a,b,op){
 const f=kernelFixture(`LD HL,first\nLD DE,N39_A\nLD BC,8\nLDIR
LD HL,second\nLD DE,N39_B\nLD BC,8\nLDIR
LD A,2\nLD (N39_A+8),A\nLD (N39_B+8),A
LD IX,0x1234\nLD IY,0x5678\nLD A,${op}\nCALL f64_operation
JP C,failed\nXOR A\nfailed:\nOUT (0xF2),A\nHALT
first:\nDB ${bytes(a).join(',')}
second:\nDB ${bytes(b).join(',')}`,{maxTstates:3_000_000});
 f.machine.run();assert.equal(f.machine.exitCode,0,JSON.stringify(f.machine.result()));
 assert.equal(f.machine.cpu.getState().registers.ix,0x1234);assert.equal(f.machine.cpu.getState().registers.iy,0x5678);
 assert.equal(f.memory.read(f.symbols.N39_R+8),2);
 return Buffer.from(f.memory.peekCpu(f.symbols.N39_R,8));
}
// Compare raw IEEE results, including signed zero and gradual underflow.
// JS is a test oracle here; production parsing/arithmetic is Z80 assembly.
const pairs=[[1,3],[5,3],[-5,3],[1.5,2.25],[0.1,0.2],[1,2**-53],[-1,2**-53],
 [0,Number.MIN_VALUE],[-0,-0],[-0,0],[0,-3],[Number.MIN_VALUE,2],
 [2**-1022,1.5],[2**-1022,2**-1022],[Number.MAX_VALUE,2],
 [Number.MAX_VALUE,-Number.MAX_VALUE],[Infinity,2],[Infinity,-Infinity],[NaN,1],
 [2**52+1,2**52-1],[1.234567890123456,9.876543210987654]];
for(const [a,b]of pairs)for(const [op,calc]of [[7,(x,y)=>x+y],[8,(x,y)=>x-y],[9,(x,y)=>x*y],[10,(x,y)=>x/y]]){
 if(op===10&&b===0)continue;
 test(`M39 binary64 ${a} op${op} ${b}`,()=>{
  const expected=calc(a,b),actual=probe(a,b,op);
  if(Number.isNaN(expected))assert(Number.isNaN(actual.readDoubleLE()));
  else assert.deepEqual([...actual],bytes(expected),`${actual.readDoubleLE()} != ${expected}`);
 });
}
