// B4 work in progress: managed storage tests, not migrated Perl semantics.
import test from 'node:test';
import assert from 'node:assert/strict';
import {allocatorFixture,word} from './fixture.mjs';
const pair=n=>`LD HL,${n%65536}\nLD DE,${Math.floor(n/65536)}`;
for(const [size,window] of [[1,5],[16,6],[24,10],[32,9],[64,12],[1024,13]])test(`managed ${size}-byte record resolves through window ${window}, preserves another view and reclaims storage`,()=>{
  const f=allocatorFixture(`LD HL,32\nCALL mm_init\nCALL mm_small_init
LD IX,0xE800\nLD HL,${size}\nCALL record_init\nJP C,failed
LD IY,0xA1B2\nCALL record_new\nJP C,failed\nLD (0xE900),HL\nLD (0xE902),DE
LD A,${window}\nCALL record_view\nJP C,failed\nLD (0xE910),HL\nLD (0xE912),BC
LD (HL),0x5A
CALL record_new\nJP C,failed\nLD (0xE904),HL\nLD (0xE906),DE
live:\nNOP
LD HL,(0xE900)\nLD DE,(0xE902)\nCALL record_delete\nJP C,failed
LD HL,(0xE900)\nLD DE,(0xE902)\nLD A,${window}\nCALL record_view\nLD (0xE914),A
LD HL,(0xE904)\nLD DE,(0xE906)\nCALL record_delete\nJP C,failed
XOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A`,{pages:32,extraIncludes:['record.inc']});
  f.machine.advance(10_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);
  assert.equal(f.machine.done,false,f.machine.fault);assert.equal(word(f.memory,0xE912),size);
  const address=word(f.memory,0xE910);assert.equal(address>>>12,window);assert.equal(f.memory.read(address),0x5a);
  assert.ok(f.memory.peekCpu(address+1,size-1).every(b=>b===0));assert.equal(f.machine.cpu.getState().registers.iy,0xa1b2);
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(f.memory.read(0xE914),5);
  assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),15);assert.equal(word(f.memory,0xE808),0);
});

for(const pages of [18,19,20])test(`managed record creation with ${pages} RAM pages rolls back every unpublished byte`,()=>{
  const f=allocatorFixture(`LD HL,${pages}\nCALL mm_init\nCALL mm_small_init\nLD IX,0xE800\nLD HL,24\nCALL record_init
CALL record_new\nOUT (0xF0),A\nJR C,done\nCALL record_delete\nJP C,failed
done:\nXOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A`,{pages,extraIncludes:['record.inc']});
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.deepEqual(f.machine.stdout,[pages<19?1:0]);
  assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),pages-17);assert.equal(word(f.memory,0xE800),65535);
});

test('managed records retain full 32-bit identities across allocation, view and deletion',()=>{
  const f=allocatorFixture(`LD HL,32\nCALL mm_init\nCALL mm_small_init\nLD IX,0xE800\nLD HL,32\nCALL record_init
LD HL,65535\nLD (0xE804),HL\nLD HL,0x1234\nLD (0xE806),HL
CALL record_new\nJP C,failed\nLD (0xE900),HL\nLD (0xE902),DE
CALL record_new\nJP C,failed\nLD (0xE904),HL\nLD (0xE906),DE
${pair(0x1234ffff)}\nLD A,9\nCALL record_view\nJP C,failed\nLD (HL),0x47
${pair(0x12350000)}\nLD A,10\nCALL record_view\nJP C,failed\nLD (HL),0x52
${pair(0x1234ffff)}\nCALL record_delete\nJP C,failed
${pair(0x12350000)}\nCALL record_delete\nJP C,failed
XOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A`,{pages:32,extraIncludes:['record.inc']});
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);
  assert.deepEqual([...f.memory.peekCpu(0xE900,8)],[255,255,52,18,0,0,53,18]);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),15);
});
