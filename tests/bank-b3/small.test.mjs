import test from 'node:test';
import assert from 'node:assert/strict';
import {allocatorFixture,word} from './helpers.mjs';

for(const size of [1,16,17,24,32,33,64,65,128,129,256,257,512,513,1024])test(`small allocator size ${size}: growth, contents, reuse, empty-page reclamation`,()=>{
  const width=2**Math.ceil(Math.log2(Math.max(size,16))),slots=Math.floor(4032/width),count=slots*2+1;
  const f=allocatorFixture(`LD HL,32\nCALL mm_init\nCALL mm_small_init
LD IX,0xE800\nLD BC,${count}
allocate_next:\nPUSH BC\nLD HL,${size}\nCALL mm_small_alloc\nJP C,failed
LD (IX+0),L\nLD (IX+1),H\nLD (IX+2),E\nLD (IX+3),D
INC IX\nINC IX\nINC IX\nINC IX
CALL mm_map5\nLD HL,0x5000\nADD HL,DE\nLD (HL),0x5A
LD D,H\nLD E,L\nINC DE\nLD BC,${width-1}\nLDIR
POP BC\nDEC BC\nLD A,B\nOR C\nJP NZ,allocate_next
LD HL,5\nCALL mm_map5
LD IX,0xE800\nLD BC,${count}
free_next:\nPUSH BC\nLD L,(IX+0)\nLD H,(IX+1)\nLD E,(IX+2)\nLD D,(IX+3)
INC IX\nINC IX\nINC IX\nINC IX
CALL mm_small_free\nJP C,failed\nPOP BC\nDEC BC\nLD A,B\nOR C\nJR NZ,free_next
XOR A\nOUT (0xF2),A\nHALT
failed:\nOUT (0xF2),A`,{pages:32});
  // Inspect live contents at the machine-code transition, before any free.
  f.machine.advance(30_000_000,m=>m.cpu.getState().queueDepth===0&&m.cpu.getState().registers.pc===f.symbols.FREE_NEXT);
  assert.equal(f.machine.done,false,f.machine.fault);
  const records=Array.from({length:count},(_,i)=>({page:word(f.memory,0xE800+i*4),offset:word(f.memory,0xE802+i*4)}));
  assert.equal(new Set(records.map(r=>r.page)).size,3);
  for(const r of records){assert.equal(r.offset%width,64%width);assert.ok(f.memory.peekPhysical(r.page,r.offset,width).every(b=>b===0x5a));}
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(f.memory.mapping[5],5);
  assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),15);assert.ok(f.memory.peekCpu(f.symbols.SM_HEADS,14).every(b=>b===255));
});

test('small allocation failure preserves live records; invalid and repeated free are rejected',()=>{
  const f=allocatorFixture(`LD HL,18\nCALL mm_init\nCALL mm_small_init
LD HL,1024\nCALL mm_small_alloc\nLD (0xE800),HL\nLD (0xE802),DE
LD HL,1024\nCALL mm_small_alloc\nLD HL,1024\nCALL mm_small_alloc
LD HL,1024\nCALL mm_small_alloc\nLD (0xE804),A
LD HL,(0xE800)\nLD DE,65\nCALL mm_small_free\nLD (0xE805),A
LD HL,(0xE800)\nLD DE,(0xE802)\nCALL mm_small_free\nLD (0xE806),A
LD HL,(0xE800)\nLD DE,(0xE802)\nCALL mm_small_free\nLD (0xE807),A
LD HL,1024\nCALL mm_small_alloc\nLD (0xE808),HL\nLD (0xE80A),DE
XOR A\nOUT (0xF2),A`,{pages:18});
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.deepEqual(f.memory.peekCpu(0xE804,4),Uint8Array.of(1,3,0,2));
  assert.equal(word(f.memory,0xE800),word(f.memory,0xE808));assert.equal(word(f.memory,0xE802),word(f.memory,0xE80A));
  assert.equal(f.memory.peekPhysical(17,4,1)[0],3);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),0);
});

for(const size of [0,1025,65535])test(`small allocator rejects size ${size} before touching selectors`,()=>{
  const f=allocatorFixture(`LD HL,32\nCALL mm_init\nCALL mm_small_init\nready:\nLD HL,${size}\nCALL mm_small_alloc\nOUT (0xF0),A`,{pages:32});
  f.machine.advance(1_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.READY);
  const writes=f.machine.bankWrites;f.machine.run();assert.deepEqual(f.machine.stdout,[3]);assert.equal(f.machine.bankWrites,writes);
});

test('freeing holes on both sides of the bitmap cursor reuses them without losing live records',()=>{
  const f=allocatorFixture(`LD HL,32\nCALL mm_init\nCALL mm_small_init\nLD IX,0xE800\nLD B,100
allocate:\nPUSH BC\nLD HL,16\nCALL mm_small_alloc\nJP C,failed
LD (IX+0),L\nLD (IX+1),H\nLD (IX+2),E\nLD (IX+3),D
INC IX\nINC IX\nINC IX\nINC IX\nPOP BC\nDJNZ allocate
LD HL,(0xE800)\nLD DE,(0xE802)\nCALL mm_small_free\nJP C,failed
LD HL,(0xE980)\nLD DE,(0xE982)\nCALL mm_small_free\nJP C,failed
LD HL,16\nCALL mm_small_alloc\nJP C,failed\nLD (0xE990),HL\nLD (0xE992),DE
LD HL,16\nCALL mm_small_alloc\nJP C,failed\nLD (0xE994),HL\nLD (0xE996),DE
XOR A\nOUT (0xF2),A\nHALT
failed:\nOUT (0xF2),A`,{pages:32});
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);
  assert.deepEqual(f.memory.peekCpu(0xE990,4),f.memory.peekCpu(0xE800,4));
  assert.deepEqual(f.memory.peekCpu(0xE994,4),f.memory.peekCpu(0xE980,4));
  const header=f.memory.peekPhysical(word(f.memory,0xE800),0,64);
  assert.equal(header[4],100);
  for(let i=0;i<100;i++)assert.ok(header[16+(i>>>3)]&(1<<(i&7)));
});
