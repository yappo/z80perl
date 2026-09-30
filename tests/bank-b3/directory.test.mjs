import test from 'node:test';
import assert from 'node:assert/strict';
import {allocatorFixture,word} from './helpers.mjs';

const key=k=>`LD HL,${k%65536}\nLD DE,${Math.floor(k/65536)}`;
const init=pages=>`LD HL,${pages}\nCALL mm_init\nCALL mm_small_init\nLD IX,0xE800\nCALL id_namespace_init`;
const target=`CALL mm_page_alloc\nLD (ID_VALUE),HL\nLD HL,123\nLD (ID_VALUE+2),HL`;

test('Z80 radix directory stores independent 32-bit keys and reclaims every empty branch',()=>{
  const keys=[0,1,255,256,65535,65536,0x01000000,0x12345678,0x80abcdef,0xffffffff];
  const f=allocatorFixture(`${init(64)}\n${target}
${keys.map(k=>`${key(k)}\nCALL id_dir_put\nJP C,failed`).join('\n')}
LD IY,0xE900
${keys.map(k=>`${key(k)}\nCALL id_dir_get\nJP C,failed\nLD (IY+0),L\nLD (IY+1),H\nLD (IY+2),E\nLD (IY+3),D\nINC IY\nINC IY\nINC IY\nINC IY`).join('\n')}
${key(0x12345679)}\nCALL id_dir_get\nLD (0xE8F0),A
${key(1)}\nCALL id_dir_put\nLD (0xE8F1),A
live:\nNOP
${keys.toReversed().map(k=>`${key(k)}\nCALL id_dir_delete\nJP C,failed`).join('\n')}
${key(1)}\nCALL id_dir_get\nLD (0xE8F2),A
XOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A`,{pages:64});
  f.machine.advance(30_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);
  assert.equal(f.machine.done,false,f.machine.fault);
  for(let i=0;i<keys.length;i++){assert.equal(word(f.memory,0xE900+i*4),17);assert.equal(word(f.memory,0xE902+i*4),123);}
  assert.deepEqual(f.memory.peekCpu(0xE8F0,2),Uint8Array.of(5,6));
  assert.ok(word(f.memory,f.symbols.MM_FREE_COUNT)<46);
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);
  assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),46);assert.equal(word(f.memory,0xE800),65535);
  assert.equal(f.memory.read(0xE8F2),5);assert.equal(f.memory.mapping[5],5);
  assert.equal(f.machine.cpu.getState().registers.ix,0xE800);
});

for(const pages of [18,19,20])test(`directory insertion failure at ${pages} pages rolls back new metadata`,()=>{
  const f=allocatorFixture(`${init(pages)}\n${target}\n${key(0x12345678)}\nCALL id_dir_put\nLD (0xE900),A
${key(0x12345678)}\nCALL id_dir_get\nLD (0xE901),A`,{pages});
  f.machine.run();assert.equal(f.machine.fault,null);assert.deepEqual(f.memory.peekCpu(0xE900,2),Uint8Array.of(pages<20?1:0,pages<20?5:0));
  assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),pages<20?pages-18:0);
  if(pages<20){assert.equal(word(f.memory,0xE800),65535);assert.ok(f.memory.peekCpu(f.symbols.SM_HEADS,14).every(b=>b===255));}
  assert.equal(f.memory.mapping[5],5);
});

test('failed insertion below an existing root retains its previous record and free count',()=>{
  const f=allocatorFixture(`${init(20)}\n${target}\n${key(1)}\nCALL id_dir_put\nJP C,failed
${key(0xffffffff)}\nCALL id_dir_put\nLD (0xE900),A
${key(1)}\nCALL id_dir_get\nJP C,failed\nLD (0xE902),HL\nLD (0xE904),DE
${key(1)}\nCALL id_dir_delete\nJP C,failed
XOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A`,{pages:20});
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(f.memory.read(0xE900),1);
  assert.equal(word(f.memory,0xE902),17);assert.equal(word(f.memory,0xE904),123);
  assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),2);assert.equal(word(f.memory,0xE800),65535);
});

test('namespace identities are not reused after free, span the high word, and refuse wrap',()=>{
  const f=allocatorFixture(`${init(48)}\n${target}
CALL id_new\nLD (0xE900),HL\nLD (0xE902),DE
CALL id_remove\nJP C,failed
CALL id_new\nLD (0xE904),HL\nLD (0xE906),DE
${key(1)}\nCALL id_get\nLD (0xE910),A
${key(0)}\nCALL id_get\nLD (0xE911),A
LD HL,65535\nLD (0xE804),HL\nLD (0xE806),HL
CALL id_new\nJP C,failed\nLD (0xE908),HL\nLD (0xE90A),DE
CALL id_new\nLD (0xE912),A
${key(0xffffffff)}\nCALL id_get\nJP C,failed
${key(2)}\nCALL id_remove\nJP C,failed
${key(0xffffffff)}\nCALL id_remove\nJP C,failed
XOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A`,{pages:48});
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);
  assert.deepEqual([...f.memory.peekCpu(0xE900,12)],[1,0,0,0,2,0,0,0,255,255,255,255]);
  assert.deepEqual([...f.memory.peekCpu(0xE910,3)],[5,5,7]);
  assert.equal(word(f.memory,0xE808),0);assert.equal(word(f.memory,0xE80A),0);
  assert.equal(word(f.memory,0xE804),0);assert.equal(word(f.memory,0xE806),0);
  assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),30);
});

for(const [page,offset] of [[0,0],[16,0],[32,0],[65535,0],[17,4096],[17,65535],[18,0]])test(`directory rejects unallocated or invalid target ${page}:${offset}`,()=>{
  const f=allocatorFixture(`${init(32)}\n${target}\nLD HL,${page}\nLD (ID_VALUE),HL\nLD HL,${offset}\nLD (ID_VALUE+2),HL
${key(1)}\nCALL id_dir_put\nOUT (0xF0),A`,{pages:32});
  f.machine.run();assert.deepEqual(f.machine.stdout,[3]);assert.equal(word(f.memory,0xE800),65535);
  assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),14);assert.equal(f.memory.mapping[5],5);
});
