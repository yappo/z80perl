import test from 'node:test';
import assert from 'node:assert/strict';
import {spawnSync} from 'node:child_process';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
const values=[0,-0,1,1.5,1/3,-5/3,0.1,1.06,1e15,1e14,1e-4,1e-5,Number.MIN_VALUE,2**-1022,Number.MAX_VALUE,Infinity,-Infinity,NaN,1.234567890123455,9.999999999999995];
for(const n of values)test(`M39 decimal formatting ${n}`,()=>{
 const payload=Buffer.alloc(8);payload.writeDoubleLE(n);
 const p=spawnSync('build/m0/reference/perl-5.44.0/perl',['-e','print unpack("d<",pack("H*",$ARGV[0]));',payload.toString('hex')],{encoding:'utf8'});assert.equal(p.status,0,p.stderr);
 const f=kernelFixture(`LD HL,128\nCALL mm_init\nJP C,failed
LD HL,number\nLD DE,N39_A\nLD BC,8\nLDIR\nLD A,2\nLD (N39_A+8),A
CALL n39_format\nJP C,failed\nXOR A
failed:\nOUT (0xF2),A\nHALT\nnumber:\nDB ${[...payload].join(',')}`,{maxTstates:150_000_000});
 f.machine.run();assert.equal(f.machine.exitCode,0,JSON.stringify(f.machine.result()));
 const at=f.symbols.S32_LOCAL_LENGTH,len=f.memory.read(at)+256*f.memory.read(at+1);
 assert.equal(Buffer.from(f.memory.peekCpu(f.symbols.S32_BYTES,len)).toString(),p.stdout);
 assert.equal(f.memory.mapping[13],13);
});

test('M39 temporary decimal page allocation failure preserves the selected bank',()=>{
 const payload=Buffer.alloc(8);payload.writeDoubleLE(1.25);
 const f=kernelFixture(`LD HL,17\nCALL mm_init\nJP C,failed\nLD HL,number\nLD DE,N39_A\nLD BC,8\nLDIR\nLD A,2\nLD (N39_A+8),A\nCALL n39_format\nfailed:\nOUT (0xF2),A\nHALT\nnumber:\nDB ${[...payload].join(',')}`,{pages:17});
 f.machine.run();assert.equal(f.machine.exitCode,1);assert.equal(f.memory.mapping[13],13);assert.equal(f.memory.read(f.symbols.N39_PAGE),0);
});
