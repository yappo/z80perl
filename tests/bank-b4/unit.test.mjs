import test from 'node:test';
import assert from 'node:assert/strict';
import {allocatorFixture,word} from './fixture.mjs';
import {record,u32,storedId} from './inspect.mjs';
const options={pages:128,maxTstates:100_000_000,extraIncludes:['record.inc','vector.inc','value.inc','array.inc','hash.inc','value-copy.inc','element-alias.inc','unit.inc','code.inc','binding.inc','value-stack.inc']};
const set=(n,v)=>`LD HL,${v%65536}\nLD (${n}),HL\nLD HL,${Math.floor(v/65536)}\nLD (${n}+2),HL`;
const load=p=>`LD HL,(${p})\nLD DE,(${p}+2)`;
const save=p=>`LD (${p}),HL\nLD (${p}+2),DE`;
const init=pages=>`LD HL,${pages}\nCALL mm_init\nCALL mm_small_init\nCALL buf_init\nCALL vec_init\nCALL sv32_init\nCALL unit32_init`;
const finish=`XOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A\nHALT`;
const live=f=>{f.machine.advance(f.machine.options.maxTstates,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);assert.equal(f.machine.done,false,JSON.stringify(f.machine.result()));};
const finishFree=f=>{f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),f.memory.profile.ranges[0].count-17);
  for(const name of ['U32_NAMESPACE','O32_NAMESPACE','T32_NAMESPACE','VC_NAMESPACE','V32_NAMESPACE','BF_NAMESPACE'])assert.equal(storedId(f,f.symbols[name]+8),0,name);};

test('a retained unit keeps OPs and source locations alive until its last owner leaves',()=>{
  const f=allocatorFixture(`${init(128)}\nCALL unit32_new\nJP C,failed\n${save('0xE800')}
CALL unit32_retain\nJP C,failed\nCALL unit32_new_op\nJP C,failed\n${save('0xE804')}
CALL op32_view\nJP C,failed\nLD (HL),1\nINC HL\nLD (HL),1
${load('0xE800')}\nCALL unit32_new_location\nJP C,failed\n${save('0xE808')}
CALL location32_view\nJP C,failed\nLD DE,4\nADD HL,DE
LD (HL),1\nINC HL\nLD (HL),0\nINC HL\nLD (HL),1\nINC HL\nLD (HL),0
${load('0xE800')}\nCALL unit32_release\nJP C,failed
live:\nNOP
${load('0xE800')}\nCALL unit32_release\nJP C,failed
${load('0xE804')}\nCALL op32_view\nOUT (0xF0),A
${load('0xE808')}\nCALL location32_view\nOUT (0xF0),A\n${finish}`,options);
  live(f);const unit=record(f,'U32_NAMESPACE',storedId(f,0xE800),64);assert.equal(u32(unit),1);
  const op=record(f,'O32_NAMESPACE',storedId(f,0xE804));assert.equal(op[0]+op[1]*256,257);assert.equal(u32(op,28),0);
  const loc=record(f,'T32_NAMESPACE',storedId(f,0xE808),16);assert.equal(u32(loc),storedId(f,0xE800));assert.equal(u32(loc,4),65537);
  finishFree(f);assert.deepEqual(f.machine.stdout,[5,5]);
});

test('unit OP storage exceeds 64 KiB and keeps full IDs without a 512-node table limit',t=>{
  const count=2050;
  const f=allocatorFixture(`${init(128)}\nCALL unit32_new\nJP C,failed\n${save('0xE800')}
${set('O32_NAMESPACE+4',0x23450001)}\nLD BC,${count}
next_op:\nPUSH BC\n${load('0xE800')}\nCALL unit32_new_op\nJP C,failed\n${save('0xE804')}
POP BC\nDEC BC\nLD A,B\nOR C\nJR NZ,next_op
live:\nNOP\n${load('0xE800')}\nCALL unit32_release\nJP C,failed\n${finish}`,{...options,maxTstates:250_000_000});
  f.machine.advance(100_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);
  t.diagnostic(JSON.stringify({atTstates:f.machine.cpu.getState().tstates,publishedOps:storedId(f,f.symbols.O32_NAMESPACE+8)}));
  live(f);const unit=record(f,'U32_NAMESPACE',storedId(f,0xE800),64),op=record(f,'O32_NAMESPACE',storedId(f,0xE804));
  assert.equal(u32(record(f,'VC_NAMESPACE',u32(unit,4))),count);assert.equal(storedId(f,0xE804),0x23450000+count);assert.equal(u32(op,28),count-1);
  assert.equal(storedId(f,f.symbols.O32_NAMESPACE+8),count);
  t.diagnostic(JSON.stringify({allocatedTstates:f.machine.cpu.getState().tstates,minSp:f.machine.minSp,freePages:word(f.memory,f.symbols.MM_FREE_COUNT)}));
  finishFree(f);t.diagnostic(JSON.stringify({totalTstates:f.machine.cpu.getState().tstates,minSp:f.machine.minSp}));
});

test('individual folded OP deletion validates its unit and removes the owning slot',()=>{
  const f=allocatorFixture(`${init(128)}\nCALL unit32_new\nJP C,failed\n${save('0xE800')}
CALL unit32_new_op\nJP C,failed\n${save('0xE804')}
CALL unit32_new\nJP C,failed\n${save('0xE808')}\n${save('U32_OWNER')}
CALL unit32_new_op\nJP C,failed\n${save('0xE80C')}
${load('0xE804')}\nCALL op32_delete\nOUT (0xF0),A
${load('0xE800')}\n${save('U32_OWNER')}\n${load('0xE804')}\nCALL op32_delete\nJP C,failed
${load('0xE804')}\nCALL op32_view\nOUT (0xF0),A
${load('0xE800')}\nCALL unit32_new_op\nJP C,failed\n${save('0xE810')}
live:\nNOP\n${load('0xE800')}\nCALL unit32_release\nJP C,failed\n${load('0xE808')}\nCALL unit32_release\nJP C,failed\n${finish}`,options);
  live(f);assert.deepEqual(f.machine.stdout,[3,5]);assert.notEqual(storedId(f,0xE810),storedId(f,0xE804));
  assert.equal(u32(record(f,'O32_NAMESPACE',storedId(f,0xE810)),28),1);assert.equal(storedId(f,f.symbols.O32_NAMESPACE+8),2);finishFree(f);
});

for(const pages of [18,19,20,21,22,23,24])test(`unit creation rollback with ${pages} RAM pages returns every partial owner`,()=>{
  const f=allocatorFixture(`${init(pages)}\nCALL unit32_new\nJR C,done\nCALL unit32_release\nJP C,failed\ndone:\n${finish}`,{...options,pages});
  finishFree(f);
});

test('failed OP identity publication leaves a unit empty and reclaimable',()=>{
  const f=allocatorFixture(`${init(128)}\nCALL unit32_new\nJP C,failed\n${save('0xE800')}
${set('O32_NAMESPACE+4',0)}\n${load('0xE800')}\nCALL unit32_new_op\nOUT (0xF0),A
live:\nNOP\n${load('0xE800')}\nCALL unit32_release\nJP C,failed\n${finish}`,options);
  live(f);assert.deepEqual(f.machine.stdout,[7]);const unit=record(f,'U32_NAMESPACE',storedId(f,0xE800),64);
  assert.equal(u32(record(f,'VC_NAMESPACE',u32(unit,4))),0);finishFree(f);
});

test('unit constants are readonly snapshots with explicit token and unit owners',()=>{
  const f=allocatorFixture(`${init(128)}\nCALL unit32_new\nJP C,failed\n${save('0xE800')}
LD BC,43\nCALL sv32_make_iv\nJP C,failed\n${save('0xE804')}\n${save('U32_VALUE')}
${load('0xE800')}\nCALL unit32_constant\nJP C,failed\n${save('0xE808')}\nCALL sv32_release\nJP C,failed
LD BC,44\nCALL sv32_make_iv\nJP C,failed\n${save('0xE80C')}\n${save('V32_SOURCE_ID')}
${load('0xE804')}\nCALL sv32_assign\nJP C,failed
live:\nNOP
${load('0xE800')}\nCALL unit32_forget_constant\nJP C,failed
${load('0xE800')}\nCALL unit32_forget_constant\nOUT (0xF0),A
${load('0xE808')}\nCALL sv32_view\nOUT (0xF0),A
${load('0xE800')}\nCALL unit32_release\nJP C,failed
${load('0xE804')}\nCALL sv32_release\nJP C,failed\n${load('0xE80C')}\nCALL sv32_release\nJP C,failed\n${finish}`,options);
  live(f);const constant=record(f,'V32_NAMESPACE',storedId(f,0xE808));assert.equal(constant[1]&128,128);assert.equal(u32(constant,4),1);assert.equal(u32(constant,8),43);
  assert.equal(u32(record(f,'V32_NAMESPACE',storedId(f,0xE804)),8),44);finishFree(f);assert.deepEqual(f.machine.stdout,[5,5]);
});

test('unit releases its code-reference pool while an external CV keeps the arena alive',()=>{
  const f=allocatorFixture(`${init(128)}\nCALL unit32_new\nJP C,failed\n${save('0xE800')}
${set('C32_ENTRY',0)}\n${set('C32_FUNCTION',0)}\n${load('0xE800')}\nCALL cv32_new\nJP C,failed\n${save('0xE804')}
CALL sv32_make_rv\nJP C,failed\n${save('0xE808')}\n${save('U32_VALUE')}
${load('0xE804')}\nCALL sv32_release\nJP C,failed
${load('0xE800')}\nCALL unit32_constant\nJP C,failed\nCALL sv32_release\nJP C,failed\nXOR A\nOUT (0xF0),A
live:\nNOP\n${load('0xE800')}\nCALL unit32_release\nJP C,failed\n${load('0xE808')}\nCALL sv32_release\nJP C,failed\n${finish}`,options);
  live(f);assert.deepEqual(f.machine.stdout,[0]);const unit=record(f,'U32_NAMESPACE',storedId(f,0xE800),64),av=record(f,'V32_NAMESPACE',u32(unit,12));
  assert.equal(u32(record(f,'VC_NAMESPACE',u32(av,8))),1);assert.equal(u32(unit),2);finishFree(f);
});

test('literal pool insertion failure releases the new snapshot and keeps its source',()=>{
  const f=allocatorFixture(`${init(128)}\nCALL unit32_new\nJP C,failed\n${save('0xE800')}
LD BC,88\nCALL sv32_make_iv\nJP C,failed\n${save('0xE804')}\n${save('U32_VALUE')}
${load('0xE800')}\nCALL unit32_view\nJP C,failed\nLD DE,12\nADD HL,DE\nLD C,(HL)\nINC HL\nLD B,(HL)\nINC HL\nLD E,(HL)\nINC HL\nLD D,(HL)\nLD H,B\nLD L,C
CALL sv32_view\nJP C,failed\nINC HL\nSET 7,(HL)
${load('0xE800')}\nCALL unit32_constant\nOUT (0xF0),A
live:\nNOP\n${load('0xE800')}\nCALL unit32_release\nJP C,failed\n${load('0xE804')}\nCALL sv32_release\nJP C,failed\n${finish}`,options);
  live(f);assert.deepEqual(f.machine.stdout,[10]);assert.equal(u32(record(f,'V32_NAMESPACE',storedId(f,0xE804)),4),1);
  assert.equal(storedId(f,f.symbols.V32_NAMESPACE+8),2);finishFree(f);
});

for(const kind of ['undef','IV','PV'])test(`exclusive ${kind} literal transfers its sole owner without changing its identity`,()=>{
 const make=kind==='undef'?'CALL sv32_new':kind==='IV'?'LD BC,43\nCALL sv32_make_iv':`LD HL,3\nLD DE,0\nCALL buf_new\nJP C,failed\n${save('0xE810')}\nCALL sv32_make_pv\nJP C,failed\n${save('0xE804')}\n${load('0xE810')}\nCALL buf_release\nJP C,failed\n${load('0xE804')}`;
 const f=allocatorFixture(`${init(128)}\nCALL unit32_new\nJP C,failed\n${save('0xE800')}\n${make}\nJP C,failed\n${save('0xE804')}\n${save('U32_VALUE')}
${load('0xE800')}\nCALL unit32_adopt_constant\nJP C,failed\n${save('0xE808')}
live:\nNOP\n${load('0xE800')}\nCALL unit32_release\nJP C,failed\n${finish}`,options);
 live(f);assert.equal(storedId(f,0xE804),storedId(f,0xE808));
 const literal=record(f,'V32_NAMESPACE',storedId(f,0xE804));assert.equal(literal[1]&192,128);assert.equal(u32(literal,4),1);
 const unit=record(f,'U32_NAMESPACE',storedId(f,0xE800),64),pool=record(f,'V32_NAMESPACE',u32(unit,12));assert.equal(u32(record(f,'VC_NAMESPACE',u32(pool,8))),1);
 finishFree(f);
});

for(const failure of ['shared','readonly-pool','allocation'])test(`failed literal ownership transfer (${failure}) preserves caller value and pool`,()=>{
 const before=failure==='shared'?`${load('0xE804')}\nCALL sv32_retain\nJP C,failed`:failure==='allocation'?set('BF_NAMESPACE+4',0):`${load('0xE800')}\nCALL unit32_view\nLD DE,4\nADD HL,DE\nCALL sv32_payload_id\nCALL sv32_view\nINC HL\nSET 7,(HL)`;
 const f=allocatorFixture(`${init(128)}\nCALL unit32_new\nJP C,failed\n${save('0xE800')}
LD BC,43\nCALL sv32_make_iv\nJP C,failed\n${save('0xE804')}\n${save('U32_VALUE')}\n${before}
${load('0xE800')}\nCALL unit32_adopt_constant\nOUT (0xF0),A
live:\nNOP\n${load('0xE800')}\nCALL unit32_release\nJP C,failed\n${load('0xE804')}\nCALL sv32_release\nJP C,failed\n${failure==='shared'?'CALL sv32_release\nJP C,failed':''}\n${finish}`,options);
 live(f);assert.deepEqual(f.machine.stdout,[{shared:3,'readonly-pool':10,allocation:7}[failure]]);
 const literal=record(f,'V32_NAMESPACE',storedId(f,0xE804));assert.equal(literal[1],0);assert.equal(u32(literal,4),failure==='shared'?2:1);assert.equal(u32(literal,8),43);
 const unit=record(f,'U32_NAMESPACE',storedId(f,0xE800),64),pool=record(f,'V32_NAMESPACE',u32(unit,12));assert.equal(u32(record(f,'VC_NAMESPACE',u32(pool,8))),0);finishFree(f);
});
