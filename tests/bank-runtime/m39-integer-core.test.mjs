import test from 'node:test';
import assert from 'node:assert/strict';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
const mask=(1n<<64n)-1n;
const bytes=n=>Array.from({length:8},(_,i)=>Number((n>>BigInt(i*8))&255n));
function probe(a,b,call,out='N39_R',size=8){
 const f=kernelFixture(`LD HL,first\nLD DE,N39_A\nLD BC,8\nLDIR
LD HL,second\nLD DE,N39_B\nLD BC,8\nLDIR
${call}
XOR A\nOUT (0xF2),A\nHALT
first:\nDB ${bytes(a).join(',')}
second:\nDB ${bytes(b).join(',')}`,{maxTstates:2_000_000});
 f.machine.run();assert.equal(f.machine.exitCode,0,JSON.stringify(f.machine.result()));
 const read=(at,n)=>Array.from(f.memory.peekCpu(at,n)).reduce((v,x,i)=>v+(BigInt(x)<<BigInt(8*i)),0n);
 return {value:read(f.symbols[out],size),remainder:read(f.symbols.N39_U,8)};
}
const pairs=[[0n,1n],[1n,1n],[32767n,3n],[65535n,65536n],[1n<<32n,37n],[(1n<<63n)-1n,2n],[1n<<63n,3n],[mask,mask],[mask,7n],[mask,1n<<63n]];
for(const [a,b]of pairs){
 test(`M39 64-bit add/subtract ${a}/${b}`,()=>{
  assert.equal(probe(a,b,'LD HL,N39_A\nLD DE,N39_B\nCALL u64_add','N39_A').value,(a+b)&mask);
  assert.equal(probe(a,b,'LD HL,N39_A\nLD DE,N39_B\nCALL u64_sub','N39_A').value,(a-b)&mask);
 });
 test(`M39 128-bit product ${a}/${b}`,()=>assert.equal(probe(a,b,'CALL u64_multiply','N39_P',16).value,a*b));
 test(`M39 64-bit quotient/remainder ${a}/${b}`,()=>{
  const r=probe(a,b,'CALL u64_divide');assert.equal(r.value,a/b);assert.equal(r.remainder,a%b);
 });
}
