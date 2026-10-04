import test from 'node:test';
import assert from 'node:assert/strict';
import {allocatorFixture,word} from './fixture.mjs';
import {record,u32,storedId} from './inspect.mjs';
const options={pages:128,maxTstates:100_000_000,extraIncludes:['record.inc','vector.inc','value.inc','array.inc','hash.inc','value-copy.inc','element-alias.inc','unit.inc','code.inc','binding.inc','value-stack.inc']};
const set=(n,v)=>`LD HL,${v%65536}\nLD (${n}),HL\nLD HL,${Math.floor(v/65536)}\nLD (${n}+2),HL`;
const load=p=>`LD HL,(${p})\nLD DE,(${p}+2)`;
const save=p=>`LD (${p}),HL\nLD (${p}+2),DE`;
const init=`LD HL,128\nCALL mm_init\nCALL mm_small_init\nCALL buf_init\nCALL vec_init\nCALL sv32_init\nCALL unit32_init\n${set('C32_ENTRY',0)}\n${set('C32_FUNCTION',0)}`;
const release=(at,kind='sv32')=>`${load(at)}\nCALL ${kind}_release\nJP C,failed`;
const finish=`XOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A\nHALT`;
const live=f=>{f.machine.advance(100_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);assert.equal(f.machine.done,false,JSON.stringify(f.machine.result()));};
const finishFree=f=>{f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);
  for(const name of ['U32_NAMESPACE','O32_NAMESPACE','T32_NAMESPACE','VC_NAMESPACE','V32_NAMESPACE','BF_NAMESPACE'])assert.equal(storedId(f,f.symbols[name]+8),0,name);};

test('code reference copies share a CV, its unit, OP and captured scalar identity',()=>{
  const f=allocatorFixture(`${init}\nCALL unit32_new\nJP C,failed\n${save('0xE800')}
CALL unit32_new_op\nJP C,failed\n${save('0xE804')}\n${save('C32_ENTRY')}
LD BC,1\nCALL sv32_make_iv\nJP C,failed\n${save('0xE808')}
${load('0xE800')}\nCALL cv32_new\nJP C,failed\n${save('0xE80C')}
${set('C32_BINDING',0x34567890)}\n${load('0xE808')}\n${save('C32_VALUE')}\n${load('0xE80C')}\nCALL cv32_capture_add\nJP C,failed
${load('0xE80C')}\nCALL sv32_make_rv\nJP C,failed\n${save('0xE810')}\nCALL sv32_clone\nJP C,failed\n${save('0xE814')}
${release('0xE80C')}\n${release('0xE800','unit32')}
LD BC,777\nCALL sv32_make_iv\nJP C,failed\n${save('0xE818')}\n${save('V32_SOURCE_ID')}\n${load('0xE808')}\nCALL sv32_assign\nJP C,failed
${release('0xE818')}\n${release('0xE808')}\n${release('0xE810')}
${load('0xE80C')}\nCALL cv32_capture_get\nJP C,failed\n${save('0xE820')}
live:\nNOP\n${release('0xE814')}\n${load('0xE804')}\nCALL op32_view\nOUT (0xF0),A\n${finish}`,options);
  live(f);const cv=record(f,'V32_NAMESPACE',storedId(f,0xE80C)),rv=record(f,'V32_NAMESPACE',storedId(f,0xE814));
  assert.equal(cv[0],3);assert.equal(u32(cv,4),1);assert.equal(u32(cv,12),storedId(f,0xE800));assert.equal(u32(cv,16),storedId(f,0xE804));
  assert.equal(rv[0],8);assert.equal(u32(rv,8),storedId(f,0xE80C));assert.equal(storedId(f,0xE820),storedId(f,0xE808));
  assert.equal(u32(record(f,'V32_NAMESPACE',storedId(f,0xE808)),8),777);assert.equal(u32(record(f,'U32_NAMESPACE',storedId(f,0xE800),64)),1);
  finishFree(f);assert.deepEqual(f.machine.stdout,[5]);
});

test('duplicate capture binding is rejected without replacing or retaining another value',()=>{
  const f=allocatorFixture(`${init}\nCALL unit32_new\nJP C,failed\n${save('0xE800')}\nCALL cv32_new\nJP C,failed\n${save('0xE804')}
LD BC,11\nCALL sv32_make_iv\nJP C,failed\n${save('0xE808')}\n${save('C32_VALUE')}
${set('C32_BINDING',1)}\n${load('0xE804')}\nCALL cv32_capture_add\nJP C,failed
LD BC,22\nCALL sv32_make_iv\nJP C,failed\n${save('0xE80C')}\n${save('C32_VALUE')}
${load('0xE804')}\nCALL cv32_capture_add\nOUT (0xF0),A
${load('0xE804')}\nCALL cv32_capture_get\nJP C,failed\n${save('0xE820')}
${set('C32_BINDING',2)}\n${load('0xE804')}\nCALL cv32_capture_get\nJP C,failed\n${save('0xE824')}\nLD A,(C32_FOUND)\nOUT (0xF0),A
live:\nNOP\n${release('0xE800','unit32')}\n${release('0xE804')}\n${release('0xE808')}\n${release('0xE80C')}\n${finish}`,options);
  live(f);assert.deepEqual(f.machine.stdout,[6,0]);assert.equal(storedId(f,0xE820),storedId(f,0xE808));assert.equal(storedId(f,0xE824),0);
  assert.equal(u32(record(f,'V32_NAMESPACE',storedId(f,0xE808)),4),2);assert.equal(u32(record(f,'V32_NAMESPACE',storedId(f,0xE80C)),4),1);finishFree(f);
});

test('256 captured code references release through the SV queue, including the last unit owner',()=>{
  const f=allocatorFixture(`${init}\nCALL unit32_new\nJP C,failed\n${save('0xE800')}\n${set('0xE804',0)}\nLD BC,256
nest:\nPUSH BC\n${load('0xE800')}\nCALL cv32_new\nJP C,failed\n${save('0xE808')}
${set('C32_BINDING',1)}\n${load('0xE804')}\n${save('C32_VALUE')}\n${load('0xE808')}\nCALL cv32_capture_add\nJP C,failed
${load('0xE808')}\nCALL sv32_make_rv\nJP C,failed\n${save('0xE80C')}\n${release('0xE808')}\n${release('0xE804')}
${load('0xE80C')}\n${save('0xE804')}\nPOP BC\nDEC BC\nLD A,B\nOR C\nJP NZ,nest
${release('0xE800','unit32')}
live:\nNOP\n${release('0xE804')}\n${finish}`,options);
  live(f);assert.equal(u32(record(f,'U32_NAMESPACE',storedId(f,0xE800),64)),256);finishFree(f);assert.ok(65534-f.machine.minSp<200);
});

test('CV construction failure returns the temporary unit owner and vector',()=>{
  const f=allocatorFixture(`${init}\nCALL unit32_new\nJP C,failed\n${save('0xE800')}\n${set('V32_NAMESPACE+4',0)}
${load('0xE800')}\nCALL cv32_new\nOUT (0xF0),A
live:\nNOP\n${release('0xE800','unit32')}\n${finish}`,options);
  live(f);assert.deepEqual(f.machine.stdout,[7]);assert.equal(u32(record(f,'U32_NAMESPACE',storedId(f,0xE800),64)),1);
  assert.equal(storedId(f,f.symbols.VC_NAMESPACE+8),3);finishFree(f);
});

test('CV rejects an entry OP owned by a different unit before retaining either unit',()=>{
  const f=allocatorFixture(`${init}\nCALL unit32_new\nJP C,failed\n${save('0xE800')}\nCALL unit32_new_op\nJP C,failed\n${save('C32_ENTRY')}
CALL unit32_new\nJP C,failed\n${save('0xE804')}\nCALL unit32_new_op\nJP C,failed
${load('0xE804')}\nCALL cv32_new\nOUT (0xF0),A
live:\nNOP\n${release('0xE800','unit32')}\n${release('0xE804','unit32')}\n${finish}`,options);
  live(f);assert.deepEqual(f.machine.stdout,[3]);for(const at of [0xE800,0xE804])assert.equal(u32(record(f,'U32_NAMESPACE',storedId(f,at),64)),1);finishFree(f);
});
