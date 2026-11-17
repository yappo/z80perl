import test from 'node:test';
import assert from 'node:assert/strict';
import {allocatorFixture,word} from './fixture.mjs';

for(const length of [1,15,16,17,31,32,33,63,64,65,127,128,129,255,256,257,511,512,513,1023,1024,1025])test(`short byte buffer boundary ${length} allocates, fills and returns all storage`,()=>{
  const f=allocatorFixture(`LD HL,32\nCALL mm_init\nCALL mm_small_init\nCALL buf_init
LD HL,${length}\nLD DE,0\nCALL buf_new\nJP C,failed
LD (0xE800),HL\nLD (0xE802),DE\nLD (BF_DST_ID),HL\nLD (BF_DST_ID+2),DE
LD HL,0\nLD (BF_DST_POS),HL\nLD (BF_DST_POS+2),HL\nLD (BF_COUNT+2),HL\nLD HL,${length}\nLD (BF_COUNT),HL
LD A,0x69\nLD (BF_FILL),A\nCALL buf_fill\nJP C,failed
LD HL,${length-1}\nLD (BF_POS),HL\nLD HL,0\nLD (BF_POS+2),HL
LD HL,(0xE800)\nLD DE,(0xE802)\nCALL buf_page\nJP C,failed
LD A,L\nOUT (0x8C),A\nLD A,H\nOUT (0x8D),A\nLD HL,0x6000\nADD HL,DE\nLD A,(HL)\nOUT (0xF0),A
LD HL,(0xE800)\nLD DE,(0xE802)\nCALL buf_release\nJP C,failed
XOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A`,{pages:32});
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.deepEqual(f.machine.stdout,[0x69]);
  assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),15);
});

test('300 small PV-sized buffers share payload and directory pages and remain independently writable',()=>{
  const f=allocatorFixture(`LD HL,32\nCALL mm_init\nCALL mm_small_init\nCALL buf_init
LD IY,0x4B00\nLD BC,300\nLD HL,0\nLD (0x4FB0),HL
new_record:\nPUSH BC\nLD HL,64\nLD DE,0\nCALL buf_new\nJP C,failed
LD (IY+0),L\nLD (IY+1),H\nLD (IY+2),E\nLD (IY+3),D\nINC IY\nINC IY\nINC IY\nINC IY
LD (BF_DST_ID),HL\nLD (BF_DST_ID+2),DE
LD HL,0\nLD (BF_DST_POS),HL\nLD (BF_DST_POS+2),HL\nLD (BF_COUNT+2),HL\nLD HL,64\nLD (BF_COUNT),HL
LD HL,(0x4FB0)\nINC HL\nLD (0x4FB0),HL\nLD A,L\nLD (BF_FILL),A\nCALL buf_fill\nJP C,failed
POP BC\nDEC BC\nLD A,B\nOR C\nJP NZ,new_record
LD IY,0x4B00\nLD BC,300\nLD HL,0\nLD (0x4FB0),HL
check_record:\nPUSH BC
LD L,(IY+0)\nLD H,(IY+1)\nLD E,(IY+2)\nLD D,(IY+3)
PUSH HL\nLD HL,0\nLD (BF_POS),HL\nLD (BF_POS+2),HL\nPOP HL
CALL buf_page\nJP C,failed
LD A,L\nOUT (0x8C),A\nLD A,H\nOUT (0x8D),A\nLD HL,0x6000\nADD HL,DE
PUSH HL\nLD HL,(0x4FB0)\nINC HL\nLD (0x4FB0),HL\nLD C,L\nPOP HL\nLD B,64
check_byte:\nLD A,(HL)\nCP C\nJP NZ,wrong_byte\nINC HL\nDJNZ check_byte
LD L,(IY+0)\nLD H,(IY+1)\nLD E,(IY+2)\nLD D,(IY+3)
CALL buf_release\nJP C,failed\nINC IY\nINC IY\nINC IY\nINC IY
POP BC\nDEC BC\nLD A,B\nOR C\nJP NZ,check_record
XOR A\nOUT (0xF2),A\nHALT\nwrong_byte:\nLD A,99\nfailed:\nOUT (0xF2),A`,{pages:32,scratchBytes:1280,maxTstates:100_000_000});
  f.machine.advance(100_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.CHECK_RECORD);
  assert.equal(f.machine.done,false,f.machine.fault);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),5);
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),15);
  assert.equal(word(f.memory,f.symbols.BF_NAMESPACE+8),0);
});

test('short buffer allocation may reuse existing slots when there are no whole free pages',()=>{
  const allocate=at=>`LD HL,64\nLD DE,0\nCALL buf_new\nJP C,failed\nLD (${at}),HL\nLD (${at}+2),DE`;
  const release=at=>`LD HL,(${at})\nLD DE,(${at}+2)\nCALL buf_release\nJP C,failed`;
  const f=allocatorFixture(`LD HL,21\nCALL mm_init\nCALL mm_small_init\nCALL buf_init
${allocate('0xE810')}\nLD HL,(MM_FREE_COUNT)\nLD (0xE800),HL
${allocate('0xE814')}\nLD HL,(MM_FREE_COUNT)\nLD (0xE802),HL
${allocate('0xE818')}\nLD HL,(MM_FREE_COUNT)\nLD (0xE804),HL
${release('0xE810')}\n${release('0xE814')}\n${release('0xE818')}
XOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A`,{pages:21});
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);
  assert.equal(word(f.memory,0xE800),1);assert.equal(word(f.memory,0xE802),0);assert.equal(word(f.memory,0xE804),0);
  assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),4);
});
