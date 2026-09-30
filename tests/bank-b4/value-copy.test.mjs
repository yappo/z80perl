import test from 'node:test';
import assert from 'node:assert/strict';
import {allocatorFixture,word} from './fixture.mjs';
const options={pages:128,maxTstates:100_000_000,extraIncludes:['record.inc','vector.inc','value.inc','array.inc','hash.inc','value-copy.inc','element-alias.inc','unit.inc','code.inc','binding.inc','value-stack.inc']};
const init=`LD HL,128\nCALL mm_init\nCALL mm_small_init\nCALL buf_init\nCALL vec_init\nCALL sv32_init`;
const load=at=>`LD HL,(${at})\nLD DE,(${at}+2)`;
const save=at=>`LD (${at}),HL\nLD (${at}+2),DE`;
const fail=`HALT\nfailed:\nOUT (0xF2),A`;
const viewout=`LD BC,24\nviewout:\nLD A,(HL)\nOUT (0xF0),A\nINC HL\nDEC BC\nLD A,B\nOR C\nJR NZ,viewout`;

test('ordinary scalar copy clears readonly while preserving the original readonly source',()=>{
  const f=allocatorFixture(`${init}\nLD BC,43\nCALL sv32_make_iv\nJP C,failed\n${save('0xE800')}
CALL sv32_clone_readonly\nJP C,failed\n${save('0xE804')}\nCALL sv32_clone\nJP C,failed\n${save('0xE808')}
CALL sv32_view\nJP C,failed\nINC HL\nLD A,(HL)\nOUT (0xF0),A
${load('0xE804')}\nCALL sv32_view\nJP C,failed\nINC HL\nLD A,(HL)\nOUT (0xF0),A
${load('0xE800')}\n${save('V32_SOURCE_ID')}\n${load('0xE804')}\nCALL sv32_assign\nOUT (0xF0),A
${load('0xE800')}\nCALL sv32_release\nJP C,failed\n${load('0xE804')}\nCALL sv32_release\nJP C,failed\n${load('0xE808')}\nCALL sv32_release\nJP C,failed
XOR A\nOUT (0xF2),A\n${fail}`,options);
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.deepEqual(f.machine.stdout,[0,128,10]);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);
});

test('scalar assignment preserves the destination identity held by a reference',()=>{
  const f=allocatorFixture(`${init}\nLD BC,1\nCALL sv32_make_iv\nJP C,failed\n${save('0xE800')}
CALL sv32_make_rv\nJP C,failed\n${save('0xE804')}
LD BC,0x8000\nCALL sv32_make_iv\nJP C,failed\n${save('0xE808')}\n${save('V32_SOURCE_ID')}
${load('0xE800')}\nCALL sv32_assign\nJP C,failed
${load('0xE804')}\nCALL sv32_view\nJP C,failed\nCALL sv32_payload_id\n${save('0xE810')}\nCALL sv32_view\nJP C,failed\n${viewout}
${load('0xE800')}\nCALL sv32_release\nJP C,failed\n${load('0xE804')}\nCALL sv32_release\nJP C,failed\n${load('0xE808')}\nCALL sv32_release\nJP C,failed
XOR A\nOUT (0xF2),A\n${fail}`,options);
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.deepEqual(f.memory.peekCpu(0xE810,4),f.memory.peekCpu(0xE800,4));
  assert.equal(f.machine.stdout[0],1);assert.equal(f.machine.stdout[4],2);assert.equal(f.machine.stdout[8],0);assert.equal(f.machine.stdout[9],128);
  assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);
});

for(const length of [1,1024,65537])test(`PV clone shares its ${length}-byte immutable payload and assignment retires the old owner`,()=>{
  const f=allocatorFixture(`${init}\nLD HL,${length%65536}\nLD DE,${Math.floor(length/65536)}\nCALL buf_new\nJP C,failed\n${save('0xE80C')}
CALL sv32_make_pv\nJP C,failed\n${save('0xE800')}\nCALL sv32_clone\nJP C,failed\n${save('0xE804')}
${load('0xE80C')}\nCALL buf_release\nJP C,failed
LD BC,55\nCALL sv32_make_iv\nJP C,failed\n${save('0xE808')}\n${save('V32_SOURCE_ID')}
${load('0xE800')}\nCALL sv32_assign\nJP C,failed
${load('0xE804')}\nCALL sv32_view\nJP C,failed\n${viewout}
${load('0xE800')}\nCALL sv32_release\nJP C,failed\n${load('0xE804')}\nCALL sv32_release\nJP C,failed\n${load('0xE808')}\nCALL sv32_release\nJP C,failed
XOR A\nOUT (0xF2),A\n${fail}`,options);
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(f.machine.stdout[0],2);
  assert.equal(f.machine.stdout[16]+f.machine.stdout[17]*256+f.machine.stdout[18]*65536,length);
  assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);assert.equal(word(f.memory,f.symbols.BF_NAMESPACE+8),0);
});

test('self-assignment keeps a PV buffer alive and does not duplicate an owner',()=>{
  const f=allocatorFixture(`${init}\nLD HL,10\nLD DE,0\nCALL buf_new\nJP C,failed\n${save('0xE804')}
CALL sv32_make_pv\nJP C,failed\n${save('0xE800')}\n${save('V32_SOURCE_ID')}
CALL sv32_assign\nJP C,failed
${load('0xE804')}\nCALL buf_release\nJP C,failed\n${load('0xE800')}\nCALL sv32_release\nJP C,failed
XOR A\nOUT (0xF2),A\n${fail}`,options);
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);
});
