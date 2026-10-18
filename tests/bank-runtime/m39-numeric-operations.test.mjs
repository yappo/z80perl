import test from 'node:test';
import assert from 'node:assert/strict';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
const mask=(1n<<64n)-1n,min=-(1n<<63n),max=(1n<<63n)-1n;
const integer=n=>[...Buffer.from(Array.from({length:8},(_,i)=>Number((n>>BigInt(i*8))&255n))),n>max?1:0];
const float=n=>{const b=Buffer.alloc(8);b.writeDoubleLE(n);return [...b,2];};
function probe(a,b,op){
 const f=kernelFixture(`LD HL,first\nLD DE,N39_A\nLD BC,9\nLDIR
LD HL,second\nLD DE,N39_B\nLD BC,9\nLDIR
LD A,${op}\nCALL n39_operation\nJP C,failed\nXOR A
failed:\nOUT (0xF2),A\nHALT
first:\nDB ${a.join(',')}\nsecond:\nDB ${b.join(',')}`,{maxTstates:3_000_000});
 f.machine.run();assert.equal(f.machine.exitCode,0,JSON.stringify(f.machine.result()));return [...f.memory.peekCpu(f.symbols.N39_R,9)];
}
const pairs=[[32767n,1n],[65536n,3n],[max,1n],[max,max],[mask,1n],[mask,mask],[min,-1n],[min,min],[min,mask],[1234567890123456789n,3n],[5n,3n],[-5n,3n]];
for(const [a,b]of pairs)for(const [op,calc]of [[7,(x,y)=>x+y],[8,(x,y)=>x-y],[9,(x,y)=>x*y],[10,(x,y)=>x/y]])test(`M39 integer promotion ${a} op${op} ${b}`,()=>{
 const exact=calc(a,b),fraction=op===10&&(a%b!==0n||(a<0n?-a:a)<=2n**53n);
 const expected=fraction||exact<min||exact>mask?float(calc(Number(a),Number(b))):integer(exact);
 assert.deepEqual(probe(integer(a),integer(b),op),expected);
});
for(const n of [max,mask,9007199254740993n])test(`M39 rounds IV to NV before mixed addition ${n}`,()=>{
 assert.deepEqual(probe(integer(n),float(-Number(n)),7),float(0));
});
