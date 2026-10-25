import test from 'node:test';
import assert from 'node:assert/strict';
import {allocatorFixture,word} from './fixture.mjs';

const options={pages:64,maxTstates:30_000_000,extraIncludes:['value.inc']};
const load=p=>`LD HL,(${p})\nLD DE,(${p}+2)`;
const save=p=>`LD (${p}),HL\nLD (${p}+2),DE`;
const copy=(a,b)=>`LD HL,${a}\nLD DE,${b}\nLD BC,4\nLDIR`;
const zero=p=>`LD HL,0\nLD (${p}),HL\nLD (${p}+2),HL`;
const release=(p,kind='sv32')=>`${load(p)}\nCALL ${kind}_release\nJP C,failed`;
const init=`LD HL,64\nCALL mm_init\nCALL mm_small_init\nCALL buf_init\nCALL vec_init\nCALL sv32_init
CALL hv32_new\nJP C,failed\n${save('0xE800')}
LD HL,1\nLD DE,0\nCALL buf_new\nJP C,failed\n${save('0xE804')}
${copy('0xE804','H32_KEY')}`;
const finish=`${release('0xE800')}\n${release('0xE804','buf')}
XOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A\nHALT`;
const ensure=`${load('0xE800')}\nCALL hv32_ensure`;
const seedZero=`${zero('H32_VALUE')}\n${load('0xE800')}\nCALL hv32_set\nJP C,failed`;
const inspect=`${load('0xE800')}\nCALL hv32_length\nJP C,failed\n${save('0xE824')}`;
const u32=(f,p)=>word(f.memory,p)+word(f.memory,p+2)*65536;
function run(body){
  const f=allocatorFixture(body,options);f.machine.run();
  assert.equal(f.machine.exitCode,0,f.machine.fault);
  assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),47);
  for(const name of ['V32_NAMESPACE','VC_NAMESPACE','BF_NAMESPACE'])assert.equal(u32(f,f.symbols[name]+8),0,name);
  return f;
}

for(const shared of [false,true])test(`hash ensure creates one mutable undef for ${shared?'an existing shared undef slot':'an absent key'} and then reuses it`,()=>{
  const f=run(`${init}\n${shared?seedZero:''}
${ensure}\nJP C,failed\n${save('0xE810')}
CALL sv32_view\nJP C,failed\nLD A,(HL)\nOUT (0xF0),A\nINC HL\nLD A,(HL)\nOUT (0xF0),A
LD HL,(V32_NAMESPACE+8)\nLD (0xE830),HL
${ensure}\nJP C,failed\n${save('0xE814')}
LD HL,(V32_NAMESPACE+8)\nLD (0xE832),HL
LD BC,37\nCALL sv32_make_iv\nJP C,failed\n${save('0xE808')}\n${copy('0xE808','V32_SOURCE_ID')}
${load('0xE810')}\nCALL sv32_assign\nJP C,failed\n${release('0xE808')}
${load('0xE800')}\nCALL hv32_get\nJP C,failed\n${save('0xE818')}
CALL sv32_view\nJP C,failed\nLD DE,8\nADD HL,DE\nLD A,(HL)\nOUT (0xF0),A
${inspect}\n${finish}`);
  assert.ok(u32(f,0xE810)>0);assert.equal(u32(f,0xE810),u32(f,0xE814));assert.equal(u32(f,0xE810),u32(f,0xE818));
  assert.equal(word(f.memory,0xE830),word(f.memory,0xE832));assert.equal(u32(f,0xE824),1);
  assert.deepEqual(f.machine.stdout,[0,0,37]);
});

test('hash ensure returns the existing scalar without replacing its identity or value',()=>{
  const f=run(`${init}
LD BC,71\nCALL sv32_make_iv\nJP C,failed\n${save('0xE808')}\n${copy('0xE808','H32_VALUE')}
${load('0xE800')}\nCALL hv32_set\nJP C,failed\n${release('0xE808')}
${ensure}\nJP C,failed\n${save('0xE810')}
CALL sv32_view\nJP C,failed\nLD DE,4\nADD HL,DE\nLD A,(HL)\nOUT (0xF0),A
LD DE,4\nADD HL,DE\nLD A,(HL)\nOUT (0xF0),A
${inspect}\n${finish}`);
  assert.equal(u32(f,0xE810),u32(f,0xE808));assert.equal(u32(f,0xE824),1);
  assert.deepEqual(f.machine.stdout,[1,71]);
});

for(const existing of [false,true])test(`readonly hash ensure rejects ${existing?'an existing shared undef slot':'an absent key'} before allocating a scalar`,()=>{
  const f=run(`${init}\n${existing?seedZero:''}
${load('0xE800')}\nCALL sv32_view\nJP C,failed\nINC HL\nSET 7,(HL)
LD HL,(V32_NAMESPACE+8)\nLD (0xE830),HL
${ensure}\nLD (0xE820),A\nJP NC,unexpected_success
LD HL,(V32_NAMESPACE+8)\nLD (0xE832),HL
${inspect}\n${finish}\nunexpected_success:\nLD A,99\nJP failed`);
  assert.equal(f.memory.read(0xE820),f.symbols.V32_E_READONLY);
  assert.equal(word(f.memory,0xE830),word(f.memory,0xE832));assert.equal(u32(f,0xE824),existing?1:0);
});

for(const existing of [false,true])test(`hash ensure allocation failure preserves ${existing?'a shared undef slot':'the absent key'} and all owners`,()=>{
  const f=run(`${init}\n${existing?seedZero:''}
${zero('V32_NAMESPACE+4')}
${ensure}\nLD (0xE820),A\nJP NC,unexpected_success
${inspect}
${load('0xE800')}\nCALL hv32_get\nJP C,failed\n${save('0xE810')}
${load('0xE800')}\nCALL hv32_exists\nJP C,failed\nLD (0xE821),A
${finish}\nunexpected_success:\nLD A,99\nJP failed`);
  assert.equal(f.memory.read(0xE820),f.symbols.MM_E_ID_EXHAUSTED);
  assert.equal(u32(f,0xE824),existing?1:0);assert.equal(u32(f,0xE810),0);assert.equal(f.memory.read(0xE821),existing?1:0);
});
