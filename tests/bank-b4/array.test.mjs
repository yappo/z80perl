import test from 'node:test';
import assert from 'node:assert/strict';
import {allocatorFixture,word} from './fixture.mjs';
const options={pages:128,maxTstates:100_000_000,extraIncludes:['record.inc','vector.inc','value.inc','array.inc','hash.inc','value-copy.inc','element-alias.inc','unit.inc','code.inc','binding.inc','value-stack.inc']};
const init=pages=>`LD HL,${pages}\nCALL mm_init\nCALL mm_small_init\nCALL buf_init\nCALL vec_init\nCALL sv32_init`;
const set=(name,n)=>`LD HL,${n%65536}\nLD (${name}),HL\nLD HL,${Math.floor(n/65536)}\nLD (${name}+2),HL`;
const load=at=>`LD HL,(${at})\nLD DE,(${at}+2)`;
const create=`CALL av32_new\nJP C,failed\nLD (0xE800),HL\nLD (0xE802),DE`;
const fail=`HALT\nfailed:\nOUT (0xF2),A`;

test('array slots own values, holes stay undef, and pop transfers an owner',()=>{
  const f=allocatorFixture(`${init(128)}\n${create}
LD BC,1234\nCALL sv32_make_iv\nJP C,failed\nLD (0xE804),HL\nLD (0xE806),DE
LD (A32_VALUE),HL\nLD (A32_VALUE+2),DE\n${set('A32_INDEX',1025)}\n${load('0xE800')}\nCALL av32_set\nJP C,failed
${load('0xE804')}\nCALL sv32_release\nJP C,failed
${load('0xE800')}\nCALL av32_length\nLD (0xE810),HL\nLD (0xE812),DE
${set('A32_INDEX',1024)}\n${load('0xE800')}\nCALL av32_get\nJP C,failed\nLD (0xE814),HL\nLD (0xE816),DE
${load('0xE800')}\nCALL av32_pop\nJP C,failed\nLD (0xE818),HL\nLD (0xE81A),DE
CALL sv32_view\nJP C,failed\nLD DE,8\nADD HL,DE\nLD E,(HL)\nINC HL\nLD D,(HL)\nLD (0xE81C),DE
${load('0xE800')}\nCALL sv32_release\nJP C,failed
${load('0xE818')}\nCALL sv32_release\nJP C,failed
XOR A\nOUT (0xF2),A\n${fail}`,options);
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(word(f.memory,0xE810),1026);assert.equal(word(f.memory,0xE812),0);
  assert.equal(word(f.memory,0xE814),0);assert.equal(word(f.memory,0xE816),0);assert.equal(word(f.memory,0xE81C),1234);
  assert.deepEqual(f.memory.peekCpu(0xE818,4),f.memory.peekCpu(0xE804,4));assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);
  assert.equal(word(f.memory,f.symbols.V32_NAMESPACE+8),0);assert.equal(word(f.memory,f.symbols.VC_NAMESPACE+8),0);assert.equal(word(f.memory,f.symbols.BF_NAMESPACE+8),0);
});

test('two arrays sharing an element keep it alive until both slots are released',()=>{
  const f=allocatorFixture(`${init(128)}\n${create}\nCALL av32_new\nJP C,failed\nLD (0xE808),HL\nLD (0xE80A),DE
LD BC,456\nCALL sv32_make_iv\nJP C,failed\nLD (0xE804),HL\nLD (0xE806),DE\nLD (A32_VALUE),HL\nLD (A32_VALUE+2),DE
${set('A32_INDEX',0)}\n${load('0xE800')}\nCALL av32_set\nJP C,failed
${load('0xE808')}\nCALL av32_set\nJP C,failed
${load('0xE804')}\nCALL sv32_release\nJP C,failed
${load('0xE800')}\nCALL sv32_release\nJP C,failed
${load('0xE804')}\nCALL sv32_view\nJP C,failed\nLD DE,4\nADD HL,DE\nLD A,(HL)\nOUT (0xF0),A
${load('0xE808')}\nCALL sv32_release\nJP C,failed
XOR A\nOUT (0xF2),A\n${fail}`,options);
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.deepEqual(f.machine.stdout,[1]);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);
});

test('failed array growth returns its temporary element owner and leaves the old length',()=>{
  const f=allocatorFixture(`${init(32)}\n${create}\nLD BC,456\nCALL sv32_make_iv\nJP C,failed\nLD (0xE804),HL\nLD (0xE806),DE
LD (A32_VALUE),HL\nLD (A32_VALUE+2),DE\n${set('A32_INDEX',65536)}\n${load('0xE800')}\nCALL av32_set\nLD (0xE810),A
${load('0xE800')}\nCALL av32_length\nLD (0xE814),HL\nLD (0xE816),DE
${load('0xE804')}\nCALL sv32_view\nJP C,failed\nLD DE,4\nADD HL,DE\nLD A,(HL)\nOUT (0xF0),A
${load('0xE800')}\nCALL sv32_release\nJP C,failed\n${load('0xE804')}\nCALL sv32_release\nJP C,failed
XOR A\nOUT (0xF2),A\n${fail}`,{...options,pages:32});
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(f.memory.read(0xE810),1);assert.equal(word(f.memory,0xE814),0);assert.equal(word(f.memory,0xE816),0);
  assert.deepEqual(f.machine.stdout,[1]);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),15);
});

test('256 nested arrays release through the iterative SV queue',()=>{
  const f=allocatorFixture(`${init(128)}\nLD BC,7\nCALL sv32_make_iv\nLD (0xE804),HL\nLD (0xE806),DE
LD BC,256
nest:\nPUSH BC\nCALL av32_new\nJP C,failed\nLD (0xE800),HL\nLD (0xE802),DE
${load('0xE804')}\nLD (A32_VALUE),HL\nLD (A32_VALUE+2),DE\n${set('A32_INDEX',0)}\n${load('0xE800')}\nCALL av32_set\nJP C,failed
${load('0xE804')}\nCALL sv32_release\nJP C,failed
${load('0xE800')}\nLD (0xE804),HL\nLD (0xE806),DE
POP BC\nDEC BC\nLD A,B\nOR C\nJP NZ,nest
${load('0xE804')}\nCALL sv32_release\nJP C,failed\nXOR A\nOUT (0xF2),A\n${fail}`,options);
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);
  assert.equal(word(f.memory,f.symbols.V32_NAMESPACE+8),0);assert.ok(65534-f.machine.minSp<120);
});

test('array slot 65536 stores a full SV ID in more than 64 KiB of live element storage',()=>{
  const f=allocatorFixture(`${init(512)}\n${create}
LD HL,0x3456\nLD (V32_NAMESPACE+6),HL
LD BC,789\nCALL sv32_make_iv\nJP C,failed\nLD (0xE804),HL\nLD (0xE806),DE
LD (A32_VALUE),HL\nLD (A32_VALUE+2),DE\n${set('A32_INDEX',65536)}\n${load('0xE800')}\nCALL av32_set\nJP C,failed
${load('0xE804')}\nCALL sv32_release\nJP C,failed
${load('0xE800')}\nCALL av32_get\nJP C,failed\nLD (0xE810),HL\nLD (0xE812),DE
${load('0xE800')}\nCALL av32_length\nLD (0xE814),HL\nLD (0xE816),DE
${load('0xE800')}\nCALL sv32_release\nJP C,failed
XOR A\nOUT (0xF2),A\n${fail}`,{...options,pages:512});
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.deepEqual(f.memory.peekCpu(0xE810,4),f.memory.peekCpu(0xE804,4));
  assert.equal(word(f.memory,0xE812),0x3456);assert.equal(word(f.memory,0xE814),1);assert.equal(word(f.memory,0xE816),1);
  assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),495);assert.ok(65534-f.machine.minSp<120);
});

for(const index of [0xffffffff])test('array index increment overflow is rejected before retaining the new value',()=>{
  const f=allocatorFixture(`${init(128)}\n${create}\nLD BC,123\nCALL sv32_make_iv\nJP C,failed\nLD (0xE804),HL\nLD (0xE806),DE
LD (A32_VALUE),HL\nLD (A32_VALUE+2),DE\n${set('A32_INDEX',index)}\n${load('0xE800')}\nCALL av32_set\nLD (0xE810),A
${load('0xE800')}\nCALL av32_length\nLD (0xE814),HL\nLD (0xE816),DE
${load('0xE804')}\nCALL sv32_view\nLD DE,4\nADD HL,DE\nLD A,(HL)\nOUT (0xF0),A
${load('0xE804')}\nCALL sv32_release\nJP C,failed\n${load('0xE800')}\nCALL sv32_release\nJP C,failed
XOR A\nOUT (0xF2),A\n${fail}`,options);
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(f.memory.read(0xE810),8);assert.equal(word(f.memory,0xE814),0);assert.equal(word(f.memory,0xE816),0);
  assert.deepEqual(f.machine.stdout,[1]);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);
});

test('readonly array rejects insertion and pop without changing its length',()=>{
  const f=allocatorFixture(`${init(128)}\n${create}\nCALL sv32_view\nINC HL\nSET 7,(HL)
${set('A32_INDEX',0)}\n${set('A32_VALUE',0)}\n${load('0xE800')}\nCALL av32_set\nOUT (0xF0),A
${load('0xE800')}\nCALL av32_pop\nOUT (0xF0),A
${load('0xE800')}\nCALL av32_length\nLD (0xE810),HL\nLD (0xE812),DE
${load('0xE800')}\nCALL sv32_release\nJP C,failed\nXOR A\nOUT (0xF2),A\n${fail}`,options);
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.deepEqual(f.machine.stdout,[10,10]);assert.equal(word(f.memory,0xE810),0);assert.equal(word(f.memory,0xE812),0);
  assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);
});
