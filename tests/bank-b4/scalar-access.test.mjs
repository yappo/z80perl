import test from 'node:test';
import assert from 'node:assert/strict';
import {allocatorFixture,word} from './fixture.mjs';
import {record,buffer,u32,storedId} from './inspect.mjs';
const options={pages:128,maxTstates:100_000_000,extraIncludes:['record.inc','vector.inc','value.inc','array.inc','hash.inc','value-copy.inc','element-alias.inc','unit.inc','code.inc','binding.inc','value-stack.inc','scalar-access.inc']};
const set=(n,v)=>`LD HL,${v%65536}\nLD (${n}),HL\nLD HL,${Math.floor(v/65536)}\nLD (${n}+2),HL`;
const load=p=>`LD HL,(${p})\nLD DE,(${p}+2)`;
const save=p=>`LD (${p}),HL\nLD (${p}+2),DE`;
const init=`LD HL,128\nCALL mm_init\nCALL mm_small_init\nCALL buf_init\nCALL vec_init\nCALL sv32_init\nCALL unit32_init\nLD A,0xF0\nLD (S32_PORT),A`;
const finish=`XOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A\nHALT`;
const release=at=>`${load(at)}\nCALL sv32_release\nJP C,failed`;
const print=at=>`${load(at)}\nCALL scalar32_print\nJP C,failed`;
const run=f=>{f.machine.run();assert.equal(f.machine.exitCode,0,JSON.stringify(f.machine.result()));};
const free=f=>assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);
const pv=(length,byte)=>`LD HL,${length%65536}\nLD DE,${Math.floor(length/65536)}\nCALL buf_new\nJP C,failed\n${save('0xE810')}\n${save('BF_DST_ID')}\n${set('BF_DST_POS',0)}\n${set('BF_COUNT',length)}\nLD A,${byte}\nLD (BF_FILL),A\nCALL buf_fill\nJP C,failed\n${load('0xE810')}\nCALL sv32_make_pv\nJP C,failed\n${save('0xE800')}\n${load('0xE810')}\nCALL buf_release\nJP C,failed`;

for(const value of [-32768,-10000,-100,-10,-1,0,1,9,10,100,32767])test(`managed scalar reads and prints signed IV ${value}`,()=>{
  const f=allocatorFixture(`${init}\nLD BC,${value&65535}\nCALL sv32_make_iv\nJP C,failed\n${save('0xE800')}
CALL scalar32_number\nJP C,failed\nLD (0xE820),HL
${load('0xE800')}\nCALL scalar32_truth\nJP C,failed\nLD (0xE822),A
${print('0xE800')}\n${load('0xE800')}\nCALL scalar32_string\nJP C,failed\n${save('0xE804')}
${print('0xE804')}\n${release('0xE800')}\n${release('0xE804')}\n${finish}`,options);
  run(f);assert.equal(Buffer.from(f.machine.stdout).toString(),String(value).repeat(2));assert.equal(word(f.memory,0xE820),value&65535);assert.equal(f.memory.read(0xE822),value?1:0);free(f);
});

test('undef reads as zero, is false and stringifies empty without modifying the SV',()=>{
  const f=allocatorFixture(`${init}\nCALL sv32_new\nJP C,failed\n${save('0xE800')}
CALL scalar32_number\nJP C,failed\nLD (0xE820),HL
${load('0xE800')}\nCALL scalar32_truth\nJP C,failed\nLD (0xE822),A
${print('0xE800')}\n${load('0xE800')}\nCALL scalar32_string\nJP C,failed\n${save('0xE804')}
live:\nNOP\n${release('0xE800')}\n${release('0xE804')}\n${finish}`,options);
  f.machine.advance(100_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);
  assert.equal(f.machine.done,false);assert.equal(record(f,'V32_NAMESPACE',storedId(f,0xE800))[0],0);
  assert.equal(u32(record(f,'V32_NAMESPACE',storedId(f,0xE804)),16),0);assert.equal(word(f.memory,0xE820),0);assert.equal(f.memory.read(0xE822),0);
  run(f);assert.deepEqual(f.machine.stdout,[]);free(f);
});

test('readonly boolean false stringifies empty, ordinary integer zero prints 0',()=>{
  const f=allocatorFixture(`${init}\nLD BC,0\nCALL sv32_make_iv\nJP C,failed\n${save('0xE800')}\n${print('0xE800')}
${load('0xE800')}\nCALL sv32_view\nINC HL\nLD (HL),129\n${print('0xE800')}
${load('0xE800')}\nCALL scalar32_string\nJP C,failed\n${save('0xE804')}\n${print('0xE804')}
${release('0xE800')}\n${release('0xE804')}\n${finish}`,options);
  run(f);assert.deepEqual(f.machine.stdout,[48]);free(f);
});

for(const [length,byte,truth] of [[0,0,0],[1,48,0],[1,49,1],[1,0,1],[2,48,1],[65537,48,1]])test(`PV truth and output use the whole ${length}-byte range (byte ${byte})`,t=>{
  const f=allocatorFixture(`${init}\n${pv(length,byte)}
${load('0xE800')}\nCALL scalar32_number\nJP C,failed\nLD (0xE820),HL
${load('0xE800')}\nCALL scalar32_truth\nJP C,failed\nLD (0xE822),A
LD IX,0x1234\nLD IY,0xABCD\n${print('0xE800')}\nLD (0xE824),IX\nLD (0xE826),IY
${release('0xE800')}\n${finish}`,{...options,maxTstates:length>65536?2_000_000_000:options.maxTstates});
  run(f);assert.equal(f.memory.read(0xE822),truth);assert.deepEqual(f.machine.stdout,Array(length).fill(byte));assert.deepEqual(f.machine.stderr,[]);assert.equal(word(f.memory,0xE820),byte===49?1:0);
  if(length>65536)t.diagnostic(JSON.stringify({tstates:f.machine.cpu.getState().tstates,note:'Full decimal conversion scans every byte; separate from output cost.'}));
  assert.equal(word(f.memory,0xE824),0x1234);assert.equal(word(f.memory,0xE826),0xabcd);assert.equal(f.memory.mapping[5],5);assert.equal(f.memory.mapping[6],6);free(f);
});

test('a paged PV slice is printed and cloned from its stored start, with no low-word truncation',()=>{
  const f=allocatorFixture(`${init}\n${pv(65538,65)}
${load('0xE800')}\nCALL sv32_view\nLD DE,12\nADD HL,DE\nLD (HL),255\nINC HL\nLD (HL),255\nINC HL\nLD (HL),0\nINC HL\nLD (HL),0\nINC HL\nLD (HL),3\nINC HL\nLD (HL),0\nINC HL\nLD (HL),0\nINC HL\nLD (HL),0
LD A,0xF1\nLD (S32_PORT),A\n${print('0xE800')}
${load('0xE800')}\nCALL scalar32_string\nJP C,failed\n${save('0xE804')}\n${print('0xE804')}
${release('0xE800')}\n${release('0xE804')}\n${finish}`,options);
  run(f);assert.deepEqual(f.machine.stdout,[]);assert.equal(Buffer.from(f.machine.stderr).toString(),'AAAAAA');free(f);
});

test('PV range failure is detected before output and preserves the window mapping',()=>{
  const f=allocatorFixture(`${init}\n${pv(1,65)}
${load('0xE800')}\nCALL sv32_view\nLD DE,16\nADD HL,DE\nLD (HL),2
${load('0xE800')}\nCALL scalar32_print\nOUT (0xF1),A
${load('0xE800')}\nCALL scalar32_truth\nOUT (0xF1),A
${load('0xE800')}\nCALL scalar32_string\nOUT (0xF1),A
${release('0xE800')}\n${finish}`,options);
  run(f);assert.deepEqual(f.machine.stdout,[]);assert.deepEqual(f.machine.stderr,[3,3,3]);assert.equal(f.memory.mapping[6],6);free(f);
});

test('element alias access reads the current scalar value without creating a missing element',()=>{
  const f=allocatorFixture(`${init}\nCALL av32_new\nJP C,failed\n${save('0xE808')}\n${set('L32_INDEX',4096)}\nXOR A\nLD (L32_NEGATIVE),A
${load('0xE808')}\nCALL alias32_array\nJP C,failed\n${save('0xE800')}\n${print('0xE800')}
LD BC,321\nCALL sv32_make_iv\nJP C,failed\n${save('0xE804')}\n${save('A32_VALUE')}\n${set('A32_INDEX',4096)}
${load('0xE808')}\nCALL av32_set\nJP C,failed\n${print('0xE800')}
${release('0xE804')}\n${release('0xE808')}\n${release('0xE800')}\n${finish}`,{...options,pages:128});
  run(f);assert.equal(Buffer.from(f.machine.stdout).toString(),'321');free(f);
});

test('reference output uses all 32 bits of referent identity and remains truthy',()=>{
  const f=allocatorFixture(`${init}\n${set('V32_NAMESPACE+4',65536)}\nLD BC,0\nCALL sv32_make_iv\nJP C,failed\n${save('0xE804')}
CALL sv32_make_rv\nJP C,failed\n${save('0xE800')}\nCALL scalar32_truth\nJP C,failed\nLD (0xE822),A
${print('0xE800')}\n${load('0xE800')}\nCALL scalar32_string\nJP C,failed\n${save('0xE808')}\n${print('0xE808')}
${release('0xE804')}\n${release('0xE800')}\n${release('0xE808')}\n${finish}`,options);
  run(f);assert.equal(f.memory.read(0xE822),1);assert.equal(Buffer.from(f.machine.stdout).toString(),'SCALAR(0x00010000)'.repeat(2));free(f);
});

for(const [length,start,count] of [[12,0,12],[70000,65535,2],[4097,4097,0]])test(`canonical hash key isolates range ${start}+${count} from a ${length}-byte PV`,()=>{
  const f=allocatorFixture(`${init}\n${pv(length,65)}\n${set('0xE840',start)}\n${set('0xE844',count)}
${load('0xE800')}\nCALL sv32_view\nLD DE,12\nADD HL,DE\nEX DE,HL\nLD HL,0xE840\nLD BC,8\nLDIR
${load('0xE800')}\nCALL scalar32_key\nJP C,failed\n${save('0xE804')}\nlive:\nNOP\n${release('0xE800')}\n${print('0xE804')}\n${release('0xE804')}\n${finish}`,options);
  f.machine.advance(100_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);assert.equal(f.machine.done,false,f.machine.fault);
  const source=record(f,'V32_NAMESPACE',storedId(f,0xE800)),key=record(f,'V32_NAMESPACE',storedId(f,0xE804));assert.equal(u32(key,12),0);assert.equal(u32(key,16),count);assert.equal(u32(source,12),start);assert.equal(u32(source,16),count);
  if(!start&&count===length)assert.equal(u32(key,8),u32(source,8));else assert.notEqual(u32(key,8),u32(source,8));assert.equal(buffer(f,u32(key,8)).length,count);
  run(f);assert.equal(Buffer.from(f.machine.stdout).toString(),'A'.repeat(count));free(f);
});

test('canonical key allocation failure releases its conversion and new buffer but retains the input slice',()=>{
  const f=allocatorFixture(`${init}\n${pv(12,65)}\n${set('0xE840',1)}\n${set('0xE844',2)}
${load('0xE800')}\nCALL sv32_view\nLD DE,12\nADD HL,DE\nEX DE,HL\nLD HL,0xE840\nLD BC,8\nLDIR
LD HL,(MM_FREE_COUNT)\nLD (0xE820),HL\n${set('V32_NAMESPACE+4',0xFFFFFFFF)}\n${load('0xE800')}\nCALL scalar32_key\nLD (0xE824),A\nLD HL,(MM_FREE_COUNT)\nLD (0xE822),HL
live:\nNOP\n${print('0xE800')}\n${release('0xE800')}\n${finish}`,options);
  f.machine.advance(100_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);assert.equal(f.machine.done,false,f.machine.fault);assert.equal(f.memory.read(0xE824),7);assert.equal(word(f.memory,0xE820),word(f.memory,0xE822));
  const source=record(f,'V32_NAMESPACE',storedId(f,0xE800));assert.equal(u32(source,4),1);assert.equal(u32(record(f,'BF_NAMESPACE',u32(source,8)),0),1);run(f);assert.equal(Buffer.from(f.machine.stdout).toString(),'AA');free(f);
});
