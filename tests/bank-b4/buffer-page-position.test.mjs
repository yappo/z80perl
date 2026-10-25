import test from 'node:test';
import assert from 'node:assert/strict';
import {allocatorFixture,word} from './fixture.mjs';

const pair=n=>`LD HL,${n%65536}\nLD DE,${Math.floor(n/65536)}`;
const position=n=>`${pair(n)}\nLD (BF_POS),HL\nLD (BF_POS+2),DE`;
const buffer='LD HL,(0xE800)\nLD DE,(0xE802)';
const done='XOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A';

test('buffer page lookup preserves offsets across 4 KiB and 64 KiB boundaries and rejects the end',()=>{
  const positions=[0,1024,4095,4096,4097,65535,65536,65537,131071,131072];
  const f=allocatorFixture(`LD HL,128\nCALL mm_init\nCALL mm_small_init\nCALL buf_init
${pair(131073)}\nCALL buf_new\nJP C,failed\nLD (0xE800),HL\nLD (0xE802),DE
LD (BF_DST_ID),HL\nLD (BF_DST_ID+2),DE
LD HL,0\nLD (BF_DST_POS),HL\nLD (BF_DST_POS+2),HL
${pair(131073)}\nLD (BF_COUNT),HL\nLD (BF_COUNT+2),DE
LD A,105\nLD (BF_FILL),A\nCALL buf_fill\nJP C,failed
${positions.map((p,i)=>`${position(p)}\n${buffer}\nCALL buf_page\nJP C,failed
LD (${0xE900+i*2}),DE
LD A,L\nOUT (0x8C),A\nLD A,H\nOUT (0x8D),A
LD HL,0x6000\nADD HL,DE\nLD A,(HL)\nOUT (0xF0),A`).join('\n')}
${position(131073)}\n${buffer}\nCALL buf_page\nLD (0xE820),A\nJP NC,unexpected_success
${position(0xffffffff)}\n${buffer}\nCALL buf_page\nLD (0xE821),A\nJP NC,unexpected_success
${buffer}\nCALL buf_release\nJP C,failed
${done}\nHALT\nunexpected_success:\nLD A,99\nJP failed`,{pages:128});
  f.machine.run();
  assert.equal(f.machine.exitCode,0,f.machine.fault);
  assert.deepEqual(f.machine.stdout,positions.map(()=>105));
  for(const [i,p] of positions.entries())assert.equal(word(f.memory,0xE900+i*2),p%4096);
  assert.equal(f.memory.read(0xE820),f.symbols.MM_E_RANGE);
  assert.equal(f.memory.read(0xE821),f.symbols.MM_E_RANGE);
  assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);
  assert.equal(f.memory.mapping[5],5);
});

test('sparse buffer page directory lookup retains every high position bit without allocating a huge payload',()=>{
  // This private-directory probe tests the full unsigned position domain.
  // Public buf_page range checks are exercised separately above.
  const positions=[0,4095,4096,65535,65536,0x01000000,0x7fffffff,0x80000000,0xfffff000,0xffffffff];
  const keys=[...new Set(positions.map(p=>Math.floor(p/4096)))];
  const f=allocatorFixture(`LD HL,64\nCALL mm_init\nCALL mm_small_init
LD IX,BF_CACHE+12\nCALL id_namespace_init
${keys.map((k,i)=>`CALL mm_page_alloc\nJP C,failed\nLD (${0xE800+i*2}),HL\nLD (ID_VALUE),HL
LD HL,0\nLD (ID_VALUE+2),HL\n${pair(k)}\nCALL id_dir_put\nJP C,failed`).join('\n')}
XOR A\nLD (BF_CACHE+20),A
${positions.map((p,i)=>`${position(p)}\nCALL buf_locate_cached\nJP C,failed
LD (${0xE900+i*4}),HL\nLD (${0xE902+i*4}),DE`).join('\n')}
${keys.map((k,i)=>`LD IX,BF_CACHE+12\n${pair(k)}\nCALL id_dir_delete\nJP C,failed
LD HL,(${0xE800+i*2})\nCALL mm_page_free\nJP C,failed`).join('\n')}
${done}`,{pages:64});
  f.machine.run();
  assert.equal(f.machine.exitCode,0,f.machine.fault);
  for(const [i,p] of positions.entries()){
    const expected=word(f.memory,0xE800+keys.indexOf(Math.floor(p/4096))*2);
    assert.equal(word(f.memory,0xE900+i*4),expected,`page for ${p}`);
    assert.equal(word(f.memory,0xE902+i*4),p%4096,`offset for ${p}`);
  }
  assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),47);
  assert.equal(f.memory.mapping[5],5);
});
