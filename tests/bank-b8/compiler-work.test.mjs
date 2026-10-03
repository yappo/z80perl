import test from 'node:test';
import assert from 'node:assert/strict';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
import {word} from '../bank-b4/fixture.mjs';
import {load,finish,set} from '../bank-runtime/fixture.mjs';
const init=`LD HL,128\nCALL mm_init\nCALL mm_small_init\nCALL buf_init\nCALL vec_init\nLD IY,0xCA00`;
const cleanup=`${load('0xCA00')}\nLD A,H\nOR L\nOR D\nOR E\nJR Z,clean\nCALL vec_delete\nJP C,failed\nclean:\nNOP`;
const run=body=>{const f=kernelFixture(`${init}\n${body}\n${cleanup}\n${finish}`,{pages:128,maxTstates:100_000_000});f.machine.run();assert.equal(f.machine.exitCode,0,JSON.stringify(f.machine.result()));assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);return f;};
for(const width of [4,8])for(const count of [0,1,32,64,65,129,1050])test(`compiler work stack width ${width} preserves LIFO order for ${count} entries and reclaims its overflow`,()=>{
 const push=count?`LD BC,${count}\npush:\nLD (VC_ITEM),BC\nLD HL,0x4321\nLD (VC_ITEM+2),HL\nLD HL,0xabcd\nLD (VC_ITEM+4),HL\nLD (VC_ITEM+6),BC\nPUSH BC\nLD A,${width}\nCALL compiler_work32_push\nPOP BC\nJP C,failed\nDEC BC\nLD A,B\nOR C\nJR NZ,push`:'';
 const f=run(`${push}\npop:\nCALL compiler_work32_pop\nJP C,failed\nOR A\nJR Z,empty\nLD HL,VC_ITEM\nLD B,${width}\nbytes:\nLD A,(HL)\nOUT (0xF0),A\nINC HL\nDJNZ bytes\nJR pop\nempty:\nNOP`);
 assert.deepEqual(f.machine.stdout,Array.from({length:count},(_,i)=>{const n=i+1;return [n&255,n>>>8,0x21,0x43,0xcd,0xab,n&255,n>>>8].slice(0,width);}).flat());
});
for(const width of [4,8])test(`failed compiler work overflow keeps ${256/width} inline records (width ${width})`,()=>{
 const f=run(`LD BC,${256/width}\nfill:\nPUSH BC\nLD (VC_ITEM),BC\nLD A,${width}\nCALL compiler_work32_push\nPOP BC\nJP C,failed\nDEC BC\nLD A,B\nOR C\nJR NZ,fill\n${set('BF_NAMESPACE+4',0)}\nLD A,${width}\nCALL compiler_work32_push\nOUT (0xF0),A\nCALL compiler_work32_pop\nJP C,failed\nLD A,(VC_ITEM)\nOUT (0xF0),A\nCALL compiler_work32_reset\nJP C,failed\nCALL compiler_work32_pop\nOUT (0xF0),A`);
 assert.deepEqual(f.machine.stdout,[7,1,0]);
});
