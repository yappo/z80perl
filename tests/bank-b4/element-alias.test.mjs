import test from 'node:test';
import assert from 'node:assert/strict';
import {allocatorFixture,word} from './fixture.mjs';
import {record,u32,storedId} from './inspect.mjs';
const options={pages:128,maxTstates:100_000_000,extraIncludes:['record.inc','vector.inc','value.inc','array.inc','hash.inc','value-copy.inc','element-alias.inc','unit.inc','code.inc','binding.inc','value-stack.inc']};
const set=(n,v)=>`LD HL,${v%65536}\nLD (${n}),HL\nLD HL,${Math.floor(v/65536)}\nLD (${n}+2),HL`;
const load=p=>`LD HL,(${p})\nLD DE,(${p}+2)`;
const save=p=>`LD (${p}),HL\nLD (${p}+2),DE`;
const init=pages=>`LD HL,${pages}\nCALL mm_init\nCALL mm_small_init\nCALL buf_init\nCALL vec_init\nCALL sv32_init`;
const release=at=>`${load(at)}\nCALL sv32_release\nJP C,failed`;
const finish=`XOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A\nHALT`;
const live=f=>{f.machine.advance(100_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);assert.equal(f.machine.done,false,JSON.stringify(f.machine.result()));};
const finishFree=f=>{f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),f.memory.profile.ranges[0].count-17);};

for(const index of [0,1025,65536])test(`deferred array slot ${index} allocates only on write and retains scalar identity`,()=>{
  const f=allocatorFixture(`${init(512)}\nCALL av32_new\nJP C,failed\n${save('0xE800')}
${set('L32_INDEX',index)}\nXOR A\nLD (L32_NEGATIVE),A\n${load('0xE800')}\nCALL alias32_array\nJP C,failed\n${save('0xE804')}
XOR A\nCALL alias32_resolve\nJP C,failed\n${save('0xE820')}
${load('0xE800')}\nCALL av32_length\nJP C,failed\n${save('0xE824')}
${load('0xE804')}\nLD A,1\nCALL alias32_resolve\nJP C,failed\n${save('0xE808')}
CALL sv32_make_rv\nJP C,failed\n${save('0xE80C')}
LD BC,1234\nCALL sv32_make_iv\nJP C,failed\n${save('0xE810')}\n${save('V32_SOURCE_ID')}
${load('0xE804')}\nLD A,1\nCALL alias32_resolve\nJP C,failed\nCALL sv32_assign\nJP C,failed
${load('0xE800')}\nCALL av32_length\nJP C,failed\n${save('0xE828')}
${release('0xE800')}\n${release('0xE810')}
live:\nNOP\n${release('0xE804')}\n${release('0xE80C')}\n${finish}`,{...options,pages:512});
  live(f);assert.equal(storedId(f,0xE820),0);assert.equal(storedId(f,0xE824),0);assert.equal(storedId(f,0xE828),index+1);
  const rv=record(f,'V32_NAMESPACE',storedId(f,0xE80C));assert.equal(u32(rv,8),storedId(f,0xE808));
  const v=record(f,'V32_NAMESPACE',storedId(f,0xE808));assert.equal(v[0],1);assert.equal(u32(v,8),1234);assert.equal(u32(v,4),2);finishFree(f);
});

test('negative deferred index resolves against the current 32-bit array length',()=>{
  const f=allocatorFixture(`${init(128)}\nCALL av32_new\nJP C,failed\n${save('0xE800')}
${set('L32_INDEX',1)}\nLD A,1\nLD (L32_NEGATIVE),A\n${load('0xE800')}\nCALL alias32_array\nJP C,failed\n${save('0xE804')}
XOR A\nCALL alias32_resolve\nJP C,failed\n${save('0xE820')}
${load('0xE804')}\nLD A,1\nCALL alias32_resolve\nOUT (0xF0),A
${set('A32_INDEX',3)}\n${load('0xE800')}\nCALL av32_ensure\nJP C,failed\n${save('0xE808')}
${load('0xE804')}\nXOR A\nCALL alias32_resolve\nJP C,failed\n${save('0xE824')}
${load('0xE800')}\nCALL av32_pop\nJP C,failed\nCALL sv32_release\nJP C,failed
${load('0xE804')}\nXOR A\nCALL alias32_resolve\nJP C,failed\n${save('0xE828')}
${load('0xE804')}\nLD A,1\nCALL alias32_resolve\nJP C,failed\n${save('0xE82C')}
${set('A32_INDEX',2)}\n${load('0xE800')}\nCALL av32_get\nJP C,failed\n${save('0xE830')}
live:\nNOP\n${release('0xE800')}\n${release('0xE804')}\n${finish}`,options);
  live(f);assert.deepEqual(f.machine.stdout,[3]);assert.equal(storedId(f,0xE820),0);assert.equal(storedId(f,0xE824),storedId(f,0xE808));
  assert.equal(storedId(f,0xE828),0);assert.notEqual(storedId(f,0xE82C),0);assert.equal(storedId(f,0xE82C),storedId(f,0xE830));finishFree(f);
});

test('deferred hash key survives caller release and resolves a deleted and recreated entry',()=>{
  const f=allocatorFixture(`${init(128)}\nCALL hv32_new\nJP C,failed\n${save('0xE800')}
LD HL,1\nLD DE,0\nCALL buf_new\nJP C,failed\n${save('0xE808')}\n${save('H32_KEY')}
${load('0xE800')}\nCALL alias32_hash\nJP C,failed\n${save('0xE804')}
${load('0xE808')}\nCALL buf_release\nJP C,failed
${load('0xE804')}\nXOR A\nCALL alias32_resolve\nJP C,failed\n${save('0xE820')}
${load('0xE800')}\nCALL hv32_length\nJP C,failed\n${save('0xE824')}
${load('0xE804')}\nLD A,1\nCALL alias32_resolve\nJP C,failed\n${save('0xE80C')}
${load('0xE808')}\n${save('H32_KEY')}\n${load('0xE800')}\nCALL hv32_delete\nJP C,failed\n${save('0xE828')}
${load('0xE804')}\nXOR A\nCALL alias32_resolve\nJP C,failed\n${save('0xE82C')}
${load('0xE804')}\nLD A,1\nCALL alias32_resolve\nJP C,failed\n${save('0xE810')}
${release('0xE800')}
live:\nNOP\n${release('0xE804')}\n${release('0xE828')}\n${finish}`,options);
  live(f);assert.equal(storedId(f,0xE820),0);assert.equal(storedId(f,0xE824),0);assert.equal(storedId(f,0xE828),storedId(f,0xE80C));
  assert.equal(storedId(f,0xE82C),0);assert.notEqual(storedId(f,0xE810),storedId(f,0xE80C));finishFree(f);
});

test('readonly container rejects a deferred write without making a hole',()=>{
  const f=allocatorFixture(`${init(128)}\nCALL av32_new\nJP C,failed\n${save('0xE800')}
${set('L32_INDEX',10)}\nXOR A\nLD (L32_NEGATIVE),A\n${load('0xE800')}\nCALL alias32_array\nJP C,failed\n${save('0xE804')}
${load('0xE800')}\nCALL sv32_view\nJP C,failed\nINC HL\nSET 7,(HL)
${load('0xE804')}\nLD A,1\nCALL alias32_resolve\nOUT (0xF0),A
${load('0xE800')}\nCALL av32_length\nJP C,failed\n${save('0xE820')}
live:\nNOP\n${release('0xE800')}\n${release('0xE804')}\n${finish}`,options);
  live(f);assert.deepEqual(f.machine.stdout,[10]);assert.equal(storedId(f,0xE820),0);finishFree(f);
});
