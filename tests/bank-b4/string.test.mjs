import test from 'node:test';
import assert from 'node:assert/strict';
import {allocatorFixture,word} from './fixture.mjs';
import {pv,record,u32,storedId} from './inspect.mjs';
const options={pages:128,maxTstates:100_000_000,extraIncludes:['record.inc','vector.inc','value.inc','array.inc','hash.inc','value-copy.inc','element-alias.inc','unit.inc','code.inc','binding.inc','value-stack.inc','string.inc']};
const set=(n,v)=>`LD HL,${v%65536}\nLD (${n}),HL\nLD HL,${Math.floor(v/65536)}\nLD (${n}+2),HL`;
const load=p=>`LD HL,(${p})\nLD DE,(${p}+2)`;
const save=p=>`LD (${p}),HL\nLD (${p}+2),DE`;
const init=pages=>`LD HL,${pages}\nCALL mm_init\nCALL mm_small_init\nCALL buf_init\nCALL vec_init\nCALL sv32_init`;
const string=(at,length,byte)=>`LD HL,${length%65536}\nLD DE,${Math.floor(length/65536)}\nCALL buf_new\nJP C,failed\n${save('0xE880')}
LD (BF_DST_ID),HL\nLD (BF_DST_ID+2),DE\n${set('BF_DST_POS',0)}\n${set('BF_COUNT',length)}\nLD A,${byte}\nLD (BF_FILL),A\nCALL buf_fill\nJP C,failed
${load('0xE880')}\nCALL sv32_make_pv\nJP C,failed\n${save(at)}\n${load('0xE880')}\nCALL buf_release\nJP C,failed`;
const release=at=>`${load(at)}\nCALL sv32_release\nJP C,failed`;
const finish=`XOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A\nHALT`;
const live=f=>{f.machine.advance(100_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);assert.equal(f.machine.done,false,JSON.stringify(f.machine.result()));};
const finishFree=f=>{f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),f.memory.profile.ranges[0].count-17);};

for(const [start,length] of [[0,0],[0,31],[4095,4097],[65536,1],[65537,0]])test(`PV slice ${start}+${length} keeps its bytes after source release`,()=>{
  const f=allocatorFixture(`${init(128)}\n${string('0xE800',65537,65)}
${set('P32_OFFSET',start)}\n${set('P32_COUNT',length)}\n${load('0xE800')}\nCALL pv32_slice\nJP C,failed\n${save('0xE804')}
${release('0xE800')}
live:\nNOP\n${release('0xE804')}\n${finish}`,options);
  live(f);assert.deepEqual(pv(f,storedId(f,0xE804)),new Uint8Array(length).fill(65));
  const s=record(f,'V32_NAMESPACE',storedId(f,0xE804));assert.equal(u32(s,12),start);assert.equal(u32(s,16),length);assert.equal(s[1],0);finishFree(f);
});

for(const [left,right] of [[0,0],[1,31],[4095,4097],[65537,4097]])test(`PV concatenation ${left}+${right} copies full ranges`,()=>{
  const f=allocatorFixture(`${init(128)}\n${string('0xE800',left,65)}\n${string('0xE804',right,66)}
${load('0xE804')}\n${save('P32_OTHER')}\n${load('0xE800')}\nCALL pv32_concat\nJP C,failed\n${save('0xE808')}
live:\nNOP\n${release('0xE800')}\n${release('0xE804')}\n${release('0xE808')}\n${finish}`,options);
  live(f);const expected=new Uint8Array(left+right).fill(65);expected.fill(66,left);
  assert.deepEqual(pv(f,storedId(f,0xE808)),expected);assert.deepEqual(pv(f,storedId(f,0xE800)),new Uint8Array(left).fill(65));
  assert.deepEqual(pv(f,storedId(f,0xE804)),new Uint8Array(right).fill(66));finishFree(f);
});

for(const [offset,count,replacement] of [[0,0,4097],[4093,4097,1025],[65535,2,0],[65536,1,4097]])test(`PV splice ${offset}+${count} with ${replacement} bytes preserves both source slices`,()=>{
  const length=65537;
  const f=allocatorFixture(`${init(128)}\n${string('0xE800',length+9,65)}\n${string('0xE804',replacement+5,66)}
${set('P32_OFFSET',3)}\n${set('P32_COUNT',length)}\n${load('0xE800')}\nCALL pv32_slice\nJP C,failed\n${save('0xE808')}
${set('P32_OFFSET',2)}\n${set('P32_COUNT',replacement)}\n${load('0xE804')}\nCALL pv32_slice\nJP C,failed\n${save('0xE80C')}
${release('0xE800')}\n${release('0xE804')}\n${load('0xE80C')}\n${save('P32_OTHER')}
${set('P32_OFFSET',offset)}\n${set('P32_COUNT',count)}\n${load('0xE808')}\nCALL pv32_splice\nJP C,failed\n${save('0xE810')}
live:\nNOP\n${release('0xE808')}\n${release('0xE80C')}\n${release('0xE810')}\n${finish}`,options);
  live(f);const expected=new Uint8Array(length-count+replacement).fill(65);expected.fill(66,offset,offset+replacement);
  assert.deepEqual(pv(f,storedId(f,0xE810)),expected);assert.deepEqual(pv(f,storedId(f,0xE808)),new Uint8Array(length).fill(65));
  assert.deepEqual(pv(f,storedId(f,0xE80C)),new Uint8Array(replacement).fill(66));finishFree(f);
});

for(const [offset,count] of [[65536,2],[65538,0],[0xffffffff,2],[1,0xffffffff]])test(`PV range ${offset}+${count} is rejected without truncation or allocation`,()=>{
  const f=allocatorFixture(`${init(128)}\n${string('0xE800',65537,65)}\nLD HL,(MM_FREE_COUNT)\nLD (0xE840),HL
${set('P32_OFFSET',offset)}\n${set('P32_COUNT',count)}\n${load('0xE800')}\nCALL pv32_slice\nOUT (0xF0),A
LD HL,(MM_FREE_COUNT)\nLD (0xE842),HL
live:\nNOP\n${release('0xE800')}\n${finish}`,options);
  live(f);assert.deepEqual(f.machine.stdout,[3]);assert.equal(word(f.memory,0xE840),word(f.memory,0xE842));
  assert.deepEqual(pv(f,storedId(f,0xE800)),new Uint8Array(65537).fill(65));finishFree(f);
});

test('PV splice failure preserves its source, replacement and their owner counts',()=>{
  const f=allocatorFixture(`${init(32)}\n${string('0xE800',8193,65)}\n${string('0xE804',8193,66)}
LD HL,(MM_FREE_COUNT)\nLD (0xE840),HL\nLD B,L\nLD A,B\nOR A\nJR Z,no_free_pages
consume_pages:\nPUSH BC\nCALL mm_page_alloc\nJP C,failed\nPOP BC\nPUSH HL\nDJNZ consume_pages
no_free_pages:
${load('0xE804')}\n${save('P32_OTHER')}\n${load('0xE800')}\nCALL pv32_concat\nOUT (0xF0),A
LD HL,(0xE840)\nLD B,L\nLD A,B\nOR A\nJR Z,pages_returned
return_pages:\nPOP HL\nPUSH BC\nCALL mm_page_free\nJP C,failed\nPOP BC\nDJNZ return_pages
pages_returned:
live:\nNOP\n${release('0xE800')}\n${release('0xE804')}\n${finish}`,{...options,pages:32});
  live(f);assert.deepEqual(f.machine.stdout,[1]);for(const [at,byte] of [[0xE800,65],[0xE804,66]]){
    assert.deepEqual(pv(f,storedId(f,at)),new Uint8Array(8193).fill(byte));assert.equal(u32(record(f,'V32_NAMESPACE',storedId(f,at)),4),1);
  }finishFree(f);
});
