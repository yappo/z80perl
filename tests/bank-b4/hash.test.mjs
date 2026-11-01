import test from 'node:test';
import assert from 'node:assert/strict';
import {allocatorFixture,word} from './fixture.mjs';
const options={pages:128,maxTstates:100_000_000,extraIncludes:['record.inc','vector.inc','value.inc','array.inc','hash.inc','value-copy.inc','element-alias.inc','unit.inc','code.inc','binding.inc','value-stack.inc']};
const set=(n,v)=>`LD HL,${v%65536}\nLD (${n}),HL\nLD HL,${Math.floor(v/65536)}\nLD (${n}+2),HL`;
const load=p=>`LD HL,(${p})\nLD DE,(${p}+2)`;
const copy=(a,b)=>`LD HL,${a}\nLD DE,${b}\nLD BC,4\nLDIR`;
const init=pages=>`LD HL,${pages}\nCALL mm_init\nCALL mm_small_init\nCALL buf_init\nCALL vec_init\nCALL sv32_init`;
const save=p=>`LD (${p}),HL\nLD (${p}+2),DE`;
const key=(at,length,byte)=>`LD HL,${length%65536}\nLD DE,${Math.floor(length/65536)}\nCALL buf_new\nJP C,failed\n${save(at)}
LD (BF_DST_ID),HL\nLD (BF_DST_ID+2),DE\n${set('BF_DST_POS',0)}\n${set('BF_COUNT',length)}\nLD A,${byte}\nLD (BF_FILL),A\nCALL buf_fill\nJP C,failed`;
const newHash=`CALL hv32_new\nJP C,failed\n${save('0xE800')}`;
const finish=`XOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A\nHALT`;
const release=(at,kind='sv32')=>`${load(at)}\nCALL ${kind}_release\nJP C,failed`;
const run=(body,opts=options)=>{const f=allocatorFixture(body,opts);f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);return f;};
const allFree=f=>{assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),f.memory.profile.ranges[0].count-17);for(const n of ['V32_NAMESPACE','VC_NAMESPACE','BF_NAMESPACE'])assert.equal(word(f.memory,f.symbols[n]+8),0,n);};

for(const length of [0,1,1024,4097,65537])test(`hash keys compare all ${length} bytes and keep the original key owner on replacement`,()=>{
  const f=run(`${init(128)}\n${newHash}\n${key('0xE804',length,65)}\n${key('0xE808',length,65)}
LD BC,123\nCALL sv32_make_iv\nJP C,failed\n${save('0xE80C')}
${copy('0xE804','H32_KEY')}\n${copy('0xE80C','H32_VALUE')}\n${load('0xE800')}\nCALL hv32_set\nJP C,failed
${release('0xE80C')}
${copy('0xE808','H32_KEY')}\n${load('0xE800')}\nCALL hv32_exists\nJP C,failed\nOUT (0xF0),A
${load('0xE800')}\nCALL hv32_get\nJP C,failed\n${save('0xE820')}
LD BC,456\nCALL sv32_make_iv\nJP C,failed\n${save('0xE810')}\n${copy('0xE810','H32_VALUE')}
${load('0xE800')}\nCALL hv32_set\nJP C,failed\n${release('0xE810')}
${load('0xE800')}\nCALL hv32_length\n${save('0xE824')}
${load('0xE80C')}\nCALL sv32_view\nLD (0xE828),A
${load('0xE800')}\nCALL hv32_get\nJP C,failed\n${save('0xE82C')}
${release('0xE808','buf')}\n${release('0xE804','buf')}\n${release('0xE800')}\n${finish}`);
  assert.deepEqual(f.machine.stdout,[1]);assert.deepEqual(f.memory.peekCpu(0xE820,4),f.memory.peekCpu(0xE80C,4));
  assert.equal(word(f.memory,0xE824),1);assert.equal(word(f.memory,0xE826),0);assert.notEqual(f.memory.read(0xE828),0);
  assert.deepEqual(f.memory.peekCpu(0xE82C,4),f.memory.peekCpu(0xE810,4));allFree(f);
});

test('hash distinguishes equal prefixes and late bytes and delete transfers ownership while preserving entry order',()=>{
  const f=run(`${init(128)}\n${newHash}\n${key('0xE804',4097,65)}\n${key('0xE808',4097,65)}
${set('BF_DST_POS',4096)}\n${set('BF_COUNT',1)}\nLD A,66\nLD (BF_FILL),A\nCALL buf_fill\nJP C,failed
${key('0xE80C',4096,65)}
LD BC,111\nCALL sv32_make_iv\nJP C,failed\n${save('0xE810')}
${copy('0xE804','H32_KEY')}\n${copy('0xE810','H32_VALUE')}\n${load('0xE800')}\nCALL hv32_set\nJP C,failed
LD BC,222\nCALL sv32_make_iv\nJP C,failed\n${save('0xE814')}
${copy('0xE808','H32_KEY')}\n${copy('0xE814','H32_VALUE')}\n${load('0xE800')}\nCALL hv32_set\nJP C,failed
LD BC,333\nCALL sv32_make_iv\nJP C,failed\n${save('0xE818')}
${copy('0xE80C','H32_KEY')}\n${copy('0xE818','H32_VALUE')}\n${load('0xE800')}\nCALL hv32_set\nJP C,failed
${release('0xE810')}\n${release('0xE814')}\n${release('0xE818')}
${copy('0xE808','H32_KEY')}\n${load('0xE800')}\nCALL hv32_delete\nJP C,failed\n${save('0xE820')}
${load('0xE800')}\nCALL hv32_exists\nJP C,failed\nOUT (0xF0),A
${load('0xE800')}\nCALL hv32_delete\nJP C,failed\n${save('0xE824')}
${load('0xE800')}\nCALL hv32_load\nJP C,failed
${set('VC_INDEX',1)}\n${load('H32_VECTOR')}\nCALL vec_read\nJP C,failed\n${copy('VC_ITEM','0xE828')}\n${copy('VC_ITEM+4','0xE82C')}
${load('0xE800')}\nCALL hv32_length\n${save('0xE830')}
${release('0xE800')}\n${load('0xE820')}\nCALL sv32_view\nJP C,failed\nLD DE,8\nADD HL,DE\nLD A,(HL)\nOUT (0xF0),A
${release('0xE820')}\n${release('0xE804','buf')}\n${release('0xE808','buf')}\n${release('0xE80C','buf')}\n${finish}`);
  assert.deepEqual(f.machine.stdout,[0,222]);assert.deepEqual(f.memory.peekCpu(0xE820,4),f.memory.peekCpu(0xE814,4));
  assert.deepEqual([...f.memory.peekCpu(0xE824,4)],[0,0,0,0]);assert.deepEqual(f.memory.peekCpu(0xE828,4),f.memory.peekCpu(0xE80C,4));
  assert.deepEqual(f.memory.peekCpu(0xE82C,4),f.memory.peekCpu(0xE818,4));assert.equal(word(f.memory,0xE830),2);allFree(f);
});

test('128 nested hashes release keys, vectors and child values without CPU recursion',()=>{
  const f=run(`${init(128)}\n${key('0xE804',1,65)}\nLD BC,7\nCALL sv32_make_iv\n${save('0xE808')}
LD BC,128
nest:\nPUSH BC\n${newHash}\n${copy('0xE804','H32_KEY')}\n${copy('0xE808','H32_VALUE')}\n${load('0xE800')}\nCALL hv32_set\nJP C,failed
${release('0xE808')}\n${copy('0xE800','0xE808')}\nPOP BC\nDEC BC\nLD A,B\nOR C\nJP NZ,nest
${release('0xE804','buf')}\n${release('0xE808')}\n${finish}`);
  allFree(f);assert.ok(65534-f.machine.minSp<120);
});

test('readonly hash rejects insertion and deletion before altering owners',()=>{
  const f=run(`${init(128)}\n${newHash}\nCALL sv32_view\nINC HL\nSET 7,(HL)
${key('0xE804',1,65)}\n${copy('0xE804','H32_KEY')}\n${set('H32_VALUE',0)}
${load('0xE800')}\nCALL hv32_set\nOUT (0xF0),A
${load('0xE800')}\nCALL hv32_delete\nOUT (0xF0),A
${load('0xE800')}\nCALL hv32_length\n${save('0xE820')}
${release('0xE804','buf')}\n${release('0xE800')}\n${finish}`);
  assert.deepEqual(f.machine.stdout,[10,10]);assert.equal(word(f.memory,0xE820),0);allFree(f);
});

test('hash growth failure keeps prior entries and returns temporary key and value owners',()=>{
  const f=run(`${init(32)}\n${newHash}\nLD BC,99\nCALL sv32_make_iv\nJP C,failed\n${save('0xE808')}
LD A,1\nLD (0xE900),A
insert:\nLD HL,1\nLD DE,0\nCALL buf_new\nJP C,failed\n${save('0xE804')}
LD (BF_DST_ID),HL\nLD (BF_DST_ID+2),DE\n${set('BF_DST_POS',0)}\n${set('BF_COUNT',1)}
LD A,(0xE900)\nLD (BF_FILL),A\nCALL buf_fill\nJP C,failed
${copy('0xE804','H32_KEY')}\n${copy('0xE808','H32_VALUE')}\n${load('0xE800')}\nCALL hv32_set\nJP C,failed
${release('0xE804','buf')}\nLD A,(0xE900)\nINC A\nLD (0xE900),A\nCP 17\nJP NZ,insert
${key('0xE804',1,17)}
; Finish any optional index growth before exhausting the storage for entries.
${copy('0xE804','H32_KEY')}\n${load('0xE800')}\nCALL hv32_exists\nJP C,failed
LD HL,0xEC00\nLD (0xE904),HL
drain:\nCALL mm_page_alloc\nJR C,drained\nEX DE,HL\nLD HL,(0xE904)\nLD (HL),E\nINC HL\nLD (HL),D\nINC HL\nLD (0xE904),HL\nJR drain
drained:\nLD HL,(0xE904)\nLD (0xE908),HL
; Exhaust existing 256-byte slots as well as whole pages. Optional hash
; indexes can leave an already allocated size-class page with spare slots.
drain_slots:\nLD HL,256\nCALL mm_small_alloc\nJR C,slots_drained\nLD B,H\nLD C,L\nLD HL,(0xE908)\nLD (HL),C\nINC HL\nLD (HL),B\nINC HL\nLD (HL),E\nINC HL\nLD (HL),D\nINC HL\nLD (0xE908),HL\nJR drain_slots
slots_drained:\n${copy('0xE804','H32_KEY')}\n${copy('0xE808','H32_VALUE')}\n${load('0xE800')}\nCALL hv32_set\nLD (0xE820),A
${load('0xE800')}\nCALL hv32_length\n${save('0xE824')}
${load('0xE808')}\nCALL sv32_view\nJP C,failed\nLD DE,4\nADD HL,DE\nLD A,(HL)\nOUT (0xF0),A
${load('0xE804')}\nCALL buf_length\nJP C,failed\nLD A,(BF_CACHE)\nOUT (0xF0),A
LD HL,(0xE904)
free_slots:\nLD DE,(0xE908)\nOR A\nSBC HL,DE\nJR Z,slots_freed\nADD HL,DE\nLD C,(HL)\nINC HL\nLD B,(HL)\nINC HL\nLD E,(HL)\nINC HL\nLD D,(HL)\nINC HL\nPUSH HL\nLD H,B\nLD L,C\nCALL mm_small_free\nJP C,failed\nPOP HL\nJR free_slots
slots_freed:\nLD HL,0xEC00
undrain:\nLD DE,(0xE904)\nOR A\nSBC HL,DE\nJR Z,undrained\nADD HL,DE\nLD E,(HL)\nINC HL\nLD D,(HL)\nINC HL\nPUSH HL\nEX DE,HL\nCALL mm_page_free\nJP C,failed\nPOP HL\nJR undrain
undrained:\n${release('0xE800')}\n${release('0xE808')}\n${release('0xE804','buf')}\n${finish}`,{...options,pages:32});
  assert.equal(f.memory.read(0xE820),1);assert.equal(word(f.memory,0xE824),16);assert.equal(word(f.memory,0xE826),0);
  assert.deepEqual(f.machine.stdout,[17,1]);allFree(f);
});
