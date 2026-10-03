import test from 'node:test';
import assert from 'node:assert/strict';
import {allocatorFixture,word} from './helpers.mjs';

for(const pages of [17,18,32,256,512])test(`Z80 allocates all ${pages-17} free pages on a ${pages}-page machine`,()=>{
  const f=allocatorFixture(`LD HL,${pages}\nCALL mm_init\nJP C,failed
LD BC,${pages-17}\nLD IX,0xE800
again:\nLD A,B\nOR C\nJR Z,exhausted\nPUSH BC\nCALL mm_page_alloc\nPOP BC\nJP C,failed
LD (IX+0),L\nLD (IX+1),H\nINC IX\nINC IX\nDEC BC\nJR again
exhausted:\nCALL mm_page_alloc\nLD (0xEFF0),A\nPUSH AF\nPOP HL\nLD (0xEFF2),HL
XOR A\nOUT (0xF2),A\nHALT
failed:\nOUT (0xF2),A`,{pages});
  const mapping=f.memory.mapping;f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);
  assert.deepEqual(Array.from({length:pages-17},(_,i)=>word(f.memory,0xE800+2*i)),Array.from({length:pages-17},(_,i)=>i+17));
  assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),0);assert.equal(f.memory.read(0xEFF0),1);assert.equal(f.memory.read(0xEFF2)&1,1);
  assert.deepEqual(f.memory.mapping,mapping);assert.equal(f.machine.cpu.getState().registers.sp,0xfffe);
});

test('free and reallocate a page; double-free and reserved/outside pages are diagnosed',()=>{
  const f=allocatorFixture(`LD HL,32\nCALL mm_init\nCALL mm_page_alloc\nLD (0xE800),HL
CALL mm_page_free\nCALL mm_page_free\nLD (0xE802),A
CALL mm_page_alloc\nLD (0xE804),HL
LD HL,16\nCALL mm_page_free\nLD (0xE806),A
LD HL,32\nCALL mm_page_free\nLD (0xE807),A
LD HL,65535\nCALL mm_page_free\nLD (0xE808),A
XOR A\nOUT (0xF2),A`,{pages:32});
  f.machine.run();assert.equal(f.machine.exitCode,0);assert.equal(word(f.memory,0xE800),17);assert.equal(word(f.memory,0xE804),17);
  assert.equal(f.memory.read(0xE802),2);assert.deepEqual(f.memory.peekCpu(0xE806,3),Uint8Array.of(3,3,3));assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),14);
});

test('24 live pages retain 96 KiB of Z80-written data after unrelated window changes and allocation failure',()=>{
  const f=allocatorFixture(`LD HL,41\nCALL mm_init\nLD IX,0xE800\nLD B,24
fill_next:\nPUSH BC\nCALL mm_page_alloc\nLD (IX+0),L\nLD (IX+1),H\nINC IX\nINC IX
CALL mm_map5\nLD A,L\nLD HL,0x5000\nLD DE,0x5001\nLD BC,4095\nLD (HL),A\nLDIR
POP BC\nDJNZ fill_next
LD HL,5\nCALL mm_map5\nCALL mm_page_alloc\nLD (0xE900),A
LD A,40\nOUT (0x8C),A\nLD A,39\nOUT (0x8E),A
LD IX,0xE800\nLD B,24
check_next:\nPUSH BC\nLD L,(IX+0)\nLD H,(IX+1)\nINC IX\nINC IX\nCALL mm_map5\nLD A,L\nLD HL,0x5000\nLD BC,4096
check_byte:\nCP (HL)\nJR NZ,corrupt\nINC HL\nDEC BC\nLD D,A\nLD A,B\nOR C\nLD A,D\nJR NZ,check_byte
POP BC\nDJNZ check_next\nXOR A\nOUT (0xF2),A\nHALT
corrupt:\nLD A,99\nOUT (0xF2),A`,{pages:41});
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(f.memory.read(0xE900),1);
  for(let page=17;page<41;page++)assert.ok(f.memory.peekPhysical(page).every(b=>b===page));
});

test('invalid initial capacity leaves existing allocator state and selectors unchanged',()=>{
  const f=allocatorFixture(`LD HL,32\nCALL mm_init\nCALL mm_page_alloc
LD HL,16\nCALL mm_init\nLD (0xE800),A
LD HL,0x8001\nCALL mm_init\nLD (0xE801),A
XOR A\nOUT (0xF2),A`,{pages:32});
  const mapping=f.memory.mapping;f.machine.run();assert.equal(f.machine.exitCode,0);assert.deepEqual(f.memory.peekCpu(0xE800,2),Uint8Array.of(3,3));
  assert.equal(word(f.memory,f.symbols.MM_RAM_COUNT),32);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),14);assert.deepEqual(f.memory.mapping,mapping);
});

test('initialization touches only the installed bitmap; virgin data remains intact and cannot be freed',()=>{
  const f=allocatorFixture(`LD HL,257\nCALL mm_init\nready:\nNOP
LD HL,18\nCALL mm_page_free\nLD (0xE800),A
CALL mm_page_alloc\nLD (0xE802),HL
CALL mm_page_free\nCALL mm_page_alloc\nLD (0xE804),HL
CALL mm_page_alloc\nLD (0xE806),HL
XOR A\nOUT (0xF2),A`,{pages:257});
  f.memory.load(16,0,new Uint8Array(4096).fill(0x5a));
  for(const p of [17,18,256])f.memory.load(p,0,new Uint8Array(4096).fill(0xa5));
  f.machine.advance(1_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.READY);
  assert.equal(f.machine.done,false);
  const bitmap=f.memory.peekPhysical(16);
  assert.deepEqual(bitmap.slice(0,3),Uint8Array.of(255,255,1));
  assert.ok(bitmap.slice(3,32).every(b=>b===0));assert.equal(bitmap[32],254);
  assert.ok(bitmap.slice(33).every(b=>b===0x5a));
  for(const p of [17,18,256])assert.ok(f.memory.peekPhysical(p).every(b=>b===0xa5));
  f.machine.run();assert.equal(f.machine.exitCode,0);
  assert.equal(f.memory.read(0xE800),2);
  assert.deepEqual([0xE802,0xE804,0xE806].map(a=>word(f.memory,a)),[17,17,18]);
  assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),238);
});

test('maximum RAM capacity allocates and returns every page, including page 32767',()=>{
  const f=allocatorFixture(`LD HL,32768\nCALL mm_init\nLD IX,17
allocate_all:\nCALL mm_page_alloc\nJP C,failed\nPUSH IX\nPOP DE\nOR A\nSBC HL,DE\nJP NZ,wrong_order
INC IX\nLD A,IXH\nCP 128\nJR NZ,allocate_all
CALL mm_page_alloc\nCP MM_E_CAPACITY\nJP NZ,wrong_order
LD IX,32767
return_all:\nPUSH IX\nPOP HL\nCALL mm_page_free\nJP C,failed\nDEC IX
PUSH IX\nPOP HL\nLD DE,16\nOR A\nSBC HL,DE\nJR NZ,return_all
CALL mm_page_alloc\nLD (0xE800),HL\nCALL mm_page_free\nJP C,failed
XOR A\nOUT (0xF2),A\nHALT
wrong_order:\nLD A,99
failed:\nOUT (0xF2),A`,{pages:32768,maxTstates:150_000_000});
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);
  assert.equal(word(f.memory,0xE800),17);
  assert.equal(word(f.memory,f.symbols.MM_VIRGIN_PAGE),32768);
  assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),32751);
  const bitmap=f.memory.peekPhysical(16);
  assert.deepEqual(bitmap.slice(0,3),Uint8Array.of(255,255,1));
  assert.ok(bitmap.slice(3).every(b=>b===0));
  assert.equal(f.memory.mapping[5],5);
});
