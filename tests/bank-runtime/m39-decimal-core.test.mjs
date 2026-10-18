import test from 'node:test';
import assert from 'node:assert/strict';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
const bytes=n=>{const out=[];do{out.push(Number(n&255n));n>>=8n;}while(n);return out;};
for(const [n,d,expected]of [[1n,10n,0.1],[106n,100n,1.06],[5n,3n,5/3],
 [10n**308n,1n,1e308],[1n,10n**308n,1e-308],[5n,10n**324n,5e-324],
 [(1n<<53n)+1n,1n,9007199254740992],[(1n<<53n)+3n,1n,9007199254740996],
 [12345678901234567890123456789n,10n**28n,1.2345678901234567]])test(`M39 exact rational ${n}/${d}`,()=>{
 const nb=bytes(n),db=bytes(d);
 const f=kernelFixture(`LD HL,128\nCALL mm_init\nJP C,failed\nCALL b39_begin\nJP C,failed
LD HL,num\nLD DE,B39_N\nLD BC,${nb.length}\nLDIR
LD HL,den\nLD DE,B39_D\nLD BC,${db.length}\nLDIR
XOR A\nLD (N39_R+9),A\nCALL b39_float\nCALL b39_end\nJP C,failed
XOR A\nfailed:\nOUT (0xF2),A\nHALT
num:\nDB ${nb.join(',')}\nden:\nDB ${db.join(',')}`,{maxTstates:30_000_000});
 f.machine.run();assert.equal(f.machine.exitCode,0,JSON.stringify(f.machine.result()));
 const actual=Buffer.from(f.memory.peekCpu(f.symbols.N39_R,8)),want=Buffer.alloc(8);want.writeDoubleLE(expected);
 assert.deepEqual(actual,want,`${actual.readDoubleLE()} != ${expected}`);
 assert.equal(f.memory.mapping[13],13);assert.equal(f.memory.read(f.symbols.N39_PAGE),0);
});
