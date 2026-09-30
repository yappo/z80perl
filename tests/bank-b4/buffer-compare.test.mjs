import test from 'node:test';
import assert from 'node:assert/strict';
import {allocatorFixture,word} from './fixture.mjs';
const set=(n,v)=>`LD HL,${v%65536}\nLD (${n}),HL\nLD HL,${Math.floor(v/65536)}\nLD (${n}+2),HL`;
const load=p=>`LD HL,(${p})\nLD DE,(${p}+2)`;
const cp=(a,b)=>`LD HL,${a}\nLD DE,${b}\nLD BC,4\nLDIR`;
const fail=`HALT\nfailed:\nOUT (0xF2),A`;
for(const [length,pos,byte,expected] of [[1,0,0x41,0],[1024,1023,0x42,255],[4097,4096,0x40,1],[65537,65536,0x42,255],[65537,65536,0x41,0]])test(`byte comparison length ${length}, changed byte ${pos} preserves both buffers`,()=>{
  const f=allocatorFixture(`LD HL,128\nCALL mm_init\nCALL mm_small_init\nCALL buf_init
LD HL,${length%65536}\nLD DE,${Math.floor(length/65536)}\nCALL buf_new\nJP C,failed\nLD (0xE800),HL\nLD (0xE802),DE
LD (BF_DST_ID),HL\nLD (BF_DST_ID+2),DE\n${set('BF_DST_POS',0)}\n${set('BF_COUNT',length)}\nLD A,0x41\nLD (BF_FILL),A\nCALL buf_fill\nJP C,failed
LD HL,${length%65536}\nLD DE,${Math.floor(length/65536)}\nCALL buf_new\nJP C,failed\nLD (0xE804),HL\nLD (0xE806),DE
LD (BF_DST_ID),HL\nLD (BF_DST_ID+2),DE\nCALL buf_fill\nJP C,failed
${set('BF_DST_POS',pos)}\n${set('BF_COUNT',1)}\nLD A,${byte}\nLD (BF_FILL),A\nCALL buf_fill\nJP C,failed
${cp('0xE800','BF_SRC_ID')}\n${set('BF_DST_POS',0)}\n${set('BF_SRC_POS',0)}\n${set('BF_COUNT',length)}
CALL buf_compare\nJP C,failed\nOUT (0xF0),A
${load('0xE800')}\nCALL buf_length\nLD (0xE810),HL\nLD (0xE812),DE
${load('0xE804')}\nCALL buf_length\nLD (0xE814),HL\nLD (0xE816),DE
${load('0xE800')}\nCALL buf_release\nJP C,failed\n${load('0xE804')}\nCALL buf_release\nJP C,failed
XOR A\nOUT (0xF2),A\n${fail}`,{pages:128});
  let comparePhase=false,writes=0;
  f.machine.options.observeBus=e=>{if(e.kind==='memory-write'&&comparePhase&&e.address>=0x6000&&e.address<0x8000)writes++;};
  // Stop when the compare routine is entered; inspect only transfer-window writes.
  f.machine.advance(30_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.BUF_COMPARE);
  assert.equal(f.machine.done,false,f.machine.fault);comparePhase=true;f.machine.run();
  assert.equal(f.machine.exitCode,0,f.machine.fault);assert.deepEqual(f.machine.stdout,[expected]);assert.equal(writes,0);
  assert.equal(word(f.memory,0xE810)+word(f.memory,0xE812)*65536,length);assert.equal(word(f.memory,0xE814)+word(f.memory,0xE816)*65536,length);
  assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);assert.deepEqual(f.memory.mapping.slice(5,8),[5,6,7]);
});
