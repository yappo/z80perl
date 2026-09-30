import test from 'node:test';
import assert from 'node:assert/strict';
import {allocatorFixture,word} from './fixture.mjs';
const options={pages:128,maxTstates:100_000_000,extraIncludes:['record.inc','vector.inc','value.inc','array.inc','hash.inc','value-copy.inc','element-alias.inc','unit.inc','code.inc','binding.inc','value-stack.inc']};
const init=`LD HL,128\nCALL mm_init\nCALL mm_small_init\nCALL buf_init\nCALL sv32_init`;
const fail=`HALT\nfailed:\nOUT (0xF2),A`;
const load=at=>`LD HL,(${at})\nLD DE,(${at}+2)`;
const outView=`LD BC,32\nview_byte:\nLD A,(HL)\nOUT (0xF0),A\nINC HL\nDEC BC\nLD A,B\nOR C\nJR NZ,view_byte`;

test('new mutable IV uses a full-width identity and 32-bit reference count',()=>{
  const f=allocatorFixture(`${init}
LD HL,65535\nLD (V32_NAMESPACE+4),HL\nLD HL,1\nLD (V32_NAMESPACE+6),HL
LD BC,0x8000\nCALL sv32_make_iv\nJP C,failed\nLD (0xE800),HL\nLD (0xE802),DE
CALL sv32_retain\nJP C,failed\nCALL sv32_view\nJP C,failed\n${outView}
${load('0xE800')}\nCALL sv32_release\nJP C,failed
${load('0xE800')}\nCALL sv32_release\nJP C,failed
${load('0xE800')}\nCALL sv32_view\nLD (0xE804),A
XOR A\nOUT (0xF2),A\n${fail}`,options);
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(f.memory.read(0xE804),5);
  assert.deepEqual([...f.memory.peekCpu(0xE800,4)],[255,255,1,0]);
  const value=f.machine.stdout;assert.equal(value.length,32);assert.equal(value[0],1);assert.equal(value[1],0);
  assert.equal(value[4],2);assert.equal(value[8],0);assert.equal(value[9],128);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);
});

for(const length of [1,63,1024,1025,4097,65537])test(`PV owns ${length} bytes through a buffer ID and frees its last owner`,()=>{
  const f=allocatorFixture(`${init}
LD HL,${length%65536}\nLD DE,${Math.floor(length/65536)}\nCALL buf_new\nJP C,failed\nLD (0xE800),HL\nLD (0xE802),DE
CALL sv32_make_pv\nJP C,failed\nLD (0xE804),HL\nLD (0xE806),DE
CALL sv32_view\nJP C,failed\n${outView}
${load('0xE800')}\nCALL buf_release\nJP C,failed
${load('0xE804')}\nCALL sv32_release\nJP C,failed
XOR A\nOUT (0xF2),A\n${fail}`,options);
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(f.machine.stdout[0],2);
  assert.equal(f.machine.stdout[16]+f.machine.stdout[17]*256+f.machine.stdout[18]*65536,length);
  assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);assert.equal(word(f.memory,f.symbols.V32_NAMESPACE+8),0);
  assert.equal(word(f.memory,f.symbols.BF_NAMESPACE+8),0);
});

test('1000 RV owners form a chain whose final release is iterative and reclaims all pages',()=>{
  const f=allocatorFixture(`${init}\nLD BC,123\nCALL sv32_make_iv\nJP C,failed\nLD (0xE800),HL\nLD (0xE802),DE
LD BC,1000
next_reference:\nPUSH BC\n${load('0xE800')}\nCALL sv32_make_rv\nJP C,failed\nPUSH DE\nPUSH HL
${load('0xE800')}\nCALL sv32_release\nJP C,failed
POP HL\nPOP DE\nLD (0xE800),HL\nLD (0xE802),DE
POP BC\nDEC BC\nLD A,B\nOR C\nJR NZ,next_reference
before_release:\nNOP
${load('0xE800')}\nCALL sv32_release\nJP C,failed
XOR A\nOUT (0xF2),A\n${fail}`,options);
  f.machine.advance(100_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.BEFORE_RELEASE);
  assert.equal(f.machine.done,false,f.machine.fault);assert.equal(word(f.memory,f.symbols.V32_NAMESPACE+8),1001);
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(word(f.memory,f.symbols.V32_NAMESPACE+8),0);
  assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);assert.equal(word(f.memory,f.symbols.V32_PENDING),0);
  assert.equal(f.memory.read(f.symbols.V32_ACTIVE),0);assert.ok(65534-f.machine.minSp<100);
});

test('shared RV target survives the first reference owner being released',()=>{
  const f=allocatorFixture(`${init}\nLD BC,456\nCALL sv32_make_iv\nJP C,failed\nLD (0xE800),HL\nLD (0xE802),DE
CALL sv32_make_rv\nJP C,failed\nLD (0xE804),HL\nLD (0xE806),DE
${load('0xE800')}\nCALL sv32_make_rv\nJP C,failed\nLD (0xE808),HL\nLD (0xE80A),DE
${load('0xE800')}\nCALL sv32_release\nJP C,failed
${load('0xE804')}\nCALL sv32_release\nJP C,failed
${load('0xE800')}\nCALL sv32_view\nJP C,failed\n${outView}
${load('0xE808')}\nCALL sv32_release\nJP C,failed
XOR A\nOUT (0xF2),A\n${fail}`,options);
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(f.machine.stdout[4],1);
  assert.equal(f.machine.stdout[8]+f.machine.stdout[9]*256,456);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);
});

test('failed RV construction preserves the original target owner',()=>{
  const f=allocatorFixture(`${init}\nLD BC,42\nCALL sv32_make_iv\nJP C,failed\nLD (0xE800),HL\nLD (0xE802),DE
PUSH HL\nLD HL,0\nLD (V32_NAMESPACE+4),HL\nLD (V32_NAMESPACE+6),HL\nPOP HL
CALL sv32_make_rv\nLD (0xE804),A
${load('0xE800')}\nCALL sv32_view\nJP C,failed\n${outView}
${load('0xE800')}\nCALL sv32_release\nJP C,failed
XOR A\nOUT (0xF2),A\n${fail}`,options);
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(f.memory.read(0xE804),7);
  assert.equal(f.machine.stdout[4],1);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);
});

test('failed PV construction releases its temporary buffer owner',()=>{
  const f=allocatorFixture(`${init}\nLD HL,17\nLD DE,0\nCALL buf_new\nJP C,failed\nLD (0xE800),HL\nLD (0xE802),DE
PUSH HL\nLD HL,0\nLD (V32_NAMESPACE+4),HL\nLD (V32_NAMESPACE+6),HL\nPOP HL
CALL sv32_make_pv\nLD (0xE804),A
${load('0xE800')}\nCALL buf_release\nJP C,failed
XOR A\nOUT (0xF2),A\n${fail}`,options);
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(f.memory.read(0xE804),7);
  assert.equal(word(f.memory,f.symbols.BF_NAMESPACE+8),0);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);
});

test('SV owners carry and borrow across 16 bits and reject a 32-bit overflow',()=>{
  const f=allocatorFixture(`${init}\nCALL sv32_new\nJP C,failed\nLD (0xE800),HL\nLD (0xE802),DE
CALL sv32_view\nJP C,failed\nLD DE,4\nADD HL,DE\nLD (HL),255\nINC HL\nLD (HL),255
${load('0xE800')}\nCALL sv32_retain\nJP C,failed\nCALL sv32_view\nJP C,failed
LD DE,4\nADD HL,DE\nLD BC,4\nLD DE,0xE810\nLDIR
${load('0xE800')}\nCALL sv32_release\nJP C,failed\nCALL sv32_view\nJP C,failed
LD DE,4\nADD HL,DE\nLD BC,4\nLD DE,0xE814\nLDIR
${load('0xE800')}\nCALL sv32_view\nJP C,failed\nLD DE,4\nADD HL,DE\nLD (HL),255\nINC HL\nLD (HL),255\nINC HL\nLD (HL),255\nINC HL\nLD (HL),255
${load('0xE800')}\nCALL sv32_retain\nLD (0xE818),A
${load('0xE800')}\nCALL sv32_view\nJP C,failed\nLD DE,4\nADD HL,DE\nLD BC,4\nLD DE,0xE81C\nLDIR
XOR A\nOUT (0xF2),A\n${fail}`,options);
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);
  assert.deepEqual([...f.memory.peekCpu(0xE810,8)],[0,0,1,0,255,255,0,0]);assert.equal(f.memory.read(0xE818),8);
  assert.ok(f.memory.peekCpu(0xE81C,4).every(b=>b===255));
});

test('shared undef has no counted owner and does not allocate storage',()=>{
  const f=allocatorFixture(`${init}\nLD HL,0\nLD DE,0\nCALL sv32_retain\nJP C,failed\nCALL sv32_release\nJP C,failed\nCALL sv32_view\nJP C,failed\n${outView}
XOR A\nOUT (0xF2),A\n${fail}`,options);
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(f.machine.stdout[0],0);assert.equal(f.machine.stdout[1],128);
  assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);assert.equal(word(f.memory,f.symbols.V32_NAMESPACE+8),0);
});
