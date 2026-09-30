import test from 'node:test';
import assert from 'node:assert/strict';
import {allocatorFixture,word} from './fixture.mjs';
import {record,u32,storedId} from './inspect.mjs';
const options={pages:128,maxTstates:100_000_000,extraIncludes:['record.inc','vector.inc','value.inc','array.inc','hash.inc','value-copy.inc','element-alias.inc','unit.inc','code.inc','binding.inc','value-stack.inc']};
const set=(n,v)=>`LD HL,${v%65536}\nLD (${n}),HL\nLD HL,${Math.floor(v/65536)}\nLD (${n}+2),HL`;
const load=p=>`LD HL,(${p})\nLD DE,(${p}+2)`;
const save=p=>`LD (${p}),HL\nLD (${p}+2),DE`;
const init=pages=>`LD HL,${pages}\nCALL mm_init\nCALL mm_small_init\nCALL buf_init\nCALL vec_init\nCALL sv32_init\nCALL unit32_init\n${set('ST32_FLOOR',0)}`;
const release=at=>`${load(at)}\nCALL sv32_release\nJP C,failed`;
const finish=`XOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A\nHALT`;
const live=f=>{f.machine.advance(100_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);assert.equal(f.machine.done,false,JSON.stringify(f.machine.result()));};
const finishFree=f=>{f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),f.memory.profile.ranges[0].count-17);};

test('value stack transfers owned values, borrows peek results and releases a truncated tail',()=>{
  const f=allocatorFixture(`${init(128)}\nCALL av32_new\nJP C,failed\n${save('0xE800')}\nLD BC,300
push_value:\nPUSH BC\nCALL sv32_make_iv\nJP C,failed\n${save('ST32_VALUE')}
${load('0xE800')}\nCALL stack32_push_owned\nJP C,failed\nPOP BC\nDEC BC\nLD A,B\nOR C\nJP NZ,push_value
${set('ST32_DISTANCE',0)}\n${load('0xE800')}\nCALL stack32_peek\nJP C,failed\n${save('0xE804')}
${load('0xE800')}\nCALL stack32_pop\nJP C,failed\n${save('0xE808')}
${set('ST32_FLOOR',20)}\n${set('ST32_COUNT',20)}\n${load('0xE800')}\nCALL stack32_truncate\nJP C,failed
${load('0xE800')}\nCALL av32_length\nJP C,failed\n${save('0xE820')}
${load('0xE800')}\nCALL stack32_pop\nOUT (0xF0),A
${set('ST32_COUNT',19)}\n${load('0xE800')}\nCALL stack32_truncate\nOUT (0xF0),A
${set('ST32_COUNT',21)}\n${load('0xE800')}\nCALL stack32_truncate\nOUT (0xF0),A
live:\nNOP\n${release('0xE800')}\n${release('0xE808')}\n${finish}`,options);
  live(f);assert.deepEqual(f.machine.stdout,[11,11,3]);assert.equal(storedId(f,0xE804),storedId(f,0xE808));assert.equal(storedId(f,0xE820),20);
  const popped=record(f,'V32_NAMESPACE',storedId(f,0xE808));assert.equal(u32(popped,4),1);assert.equal(u32(popped,8),1);
  assert.equal(storedId(f,f.symbols.V32_NAMESPACE+8),22);finishFree(f);
});

test('borrowed push adds an owner and failed owned push preserves the caller owner',()=>{
  const f=allocatorFixture(`${init(128)}\nCALL av32_new\nJP C,failed\n${save('0xE800')}
LD BC,123\nCALL sv32_make_iv\nJP C,failed\n${save('0xE804')}\n${save('ST32_VALUE')}
${load('0xE800')}\nCALL stack32_push\nJP C,failed
${load('0xE800')}\nCALL sv32_view\nJP C,failed\nINC HL\nSET 7,(HL)
${load('0xE800')}\nCALL stack32_push_owned\nOUT (0xF0),A
live:\nNOP\n${release('0xE800')}\n${release('0xE804')}\n${finish}`,options);
  live(f);assert.deepEqual(f.machine.stdout,[10]);assert.equal(u32(record(f,'V32_NAMESPACE',storedId(f,0xE804)),4),2);finishFree(f);
});

test('value stack floors and peek distances retain their high word',()=>{
  const f=allocatorFixture(`${init(512)}\nCALL av32_new\nJP C,failed\n${save('0xE800')}
LD BC,987\nCALL sv32_make_iv\nJP C,failed\n${save('0xE804')}\n${save('A32_VALUE')}
${set('A32_INDEX',65536)}\n${load('0xE800')}\nCALL av32_set\nJP C,failed\n${release('0xE804')}
${set('ST32_FLOOR',65536)}\n${set('ST32_DISTANCE',0)}\n${load('0xE800')}\nCALL stack32_peek\nJP C,failed\n${save('0xE820')}
${set('ST32_DISTANCE',1)}\n${load('0xE800')}\nCALL stack32_peek\nOUT (0xF0),A
${set('ST32_DISTANCE',65536)}\n${load('0xE800')}\nCALL stack32_peek\nOUT (0xF0),A
${load('0xE800')}\nCALL stack32_pop\nJP C,failed\n${save('0xE808')}
${load('0xE800')}\nCALL stack32_pop\nOUT (0xF0),A
live:\nNOP\n${release('0xE800')}\n${release('0xE808')}\n${finish}`,{...options,pages:512});
  live(f);assert.deepEqual(f.machine.stdout,[11,11,11]);assert.equal(storedId(f,0xE820),storedId(f,0xE804));assert.equal(storedId(f,0xE808),storedId(f,0xE804));finishFree(f);
});
