import test from 'node:test';
import assert from 'node:assert/strict';
import {allocatorFixture,word} from './fixture.mjs';

// Regression coverage for av32_ensure. The load-once change in av32_ensure
// entered the read past av32_load, but on an active execution stack it tail
// jumped to stack32_direct_get, whose RET returned straight to the caller of
// av32_ensure and skipped the shared absence check. An absent stack slot was
// therefore reported as the "no element" ID 0 with success instead of
// creating a mutable undef. These tests pin all four combinations of
// {execution stack, plain AV} x {absent slot, existing element}.
//
// Stack cases re-enter the stack after a creation: stack32_enter is what
// production context switches do, and it is what makes the direct reader
// prepare its cached view of the vector again.
const options={pages:128,maxTstates:100_000_000,extraIncludes:['record.inc','vector.inc','value.inc','array.inc','hash.inc','value-copy.inc','element-alias.inc','unit.inc','code.inc','binding.inc','value-stack.inc']};
const init=`LD HL,128
CALL mm_init
CALL mm_small_init
CALL buf_init
CALL vec_init
CALL sv32_init`;
const set=(name,n)=>`LD HL,${n%65536}\nLD (${name}),HL\nLD HL,${Math.floor(n/65536)}\nLD (${name}+2),HL`;
const load=p=>`LD HL,(${p})\nLD DE,(${p}+2)`;
const save=p=>`LD (${p}),HL\nLD (${p}+2),DE`;
const copy=(a,b)=>`LD HL,${a}\nLD DE,${b}\nLD BC,4\nLDIR`;
const release=p=>`${load(p)}\nCALL sv32_release\nJP C,failed`;
const finish=`XOR A
OUT (0xF2),A
HALT
failed:
OUT (0xF2),A
HALT`;
const u32=(f,p)=>word(f.memory,p)+word(f.memory,p+2)*65536;
function run(body){
  const f=allocatorFixture(`${init}\n${body}\n${finish}`,options);
  f.machine.run();
  assert.equal(f.machine.exitCode,0,f.machine.fault);
  for(const name of ['V32_NAMESPACE','VC_NAMESPACE','BF_NAMESPACE'])assert.equal(u32(f,f.symbols[name]+8),0,name);
  return f;
}
// Create the execution stack and publish its ID where the runtime context
// keeps the current stack ID. stack32_enter marks it active (and clears the
// direct reader's prepared view, as a context switch does).
const newStack=`CALL stack32_new
JP C,failed
${save('0xE800')}
${load('0xE800')}
LD (0xC004),HL
LD (0xC006),DE
CALL stack32_enter`;
const reenterStack=`CALL stack32_enter`;
const leaveStack=`LD A,0
LD (ST32_ACTIVE),A`;
const ensureAt=(index,at)=>`${set('A32_INDEX',index)}\n${load(at)}\nCALL av32_ensure\nJP C,failed`;
const getAt=(index,at)=>`${set('A32_INDEX',index)}\n${load(at)}\nCALL av32_get\nJP C,failed`;
const seedIv=(at,index,value,slot)=>`LD BC,${value}
CALL sv32_make_iv
JP C,failed
${save(slot)}
${copy(slot,'A32_VALUE')}
${set('A32_INDEX',index)}
${load(at)}
CALL av32_set
JP C,failed
${release(slot)}`;

test('array ensure on an active stack creates a mutable undef for an absent slot and reuses it',()=>{
  const f=run(`${newStack}
${ensureAt(0,'0xE800')}
${save('0xE810')}
${reenterStack}
${ensureAt(0,'0xE800')}
${save('0xE814')}
${getAt(0,'0xE800')}
${save('0xE818')}
LD BC,37
CALL sv32_make_iv
JP C,failed
${save('0xE808')}
${copy('0xE808','V32_SOURCE_ID')}
${load('0xE810')}
CALL sv32_assign
JP C,failed
${release('0xE808')}
${getAt(0,'0xE800')}
CALL sv32_view
JP C,failed
LD DE,8
ADD HL,DE
LD E,(HL)
INC HL
LD D,(HL)
LD (0xE81C),DE
${leaveStack}
${release('0xE800')}`);
  assert.ok(u32(f,0xE810)>0);
  assert.equal(u32(f,0xE810),u32(f,0xE814));
  assert.equal(u32(f,0xE810),u32(f,0xE818));
  assert.equal(word(f.memory,0xE81C),37);
});

test('array ensure on an active stack fills only the requested slot and leaves holes absent',()=>{
  const f=run(`${newStack}
${ensureAt(2,'0xE800')}
${save('0xE810')}
${reenterStack}
${getAt(0,'0xE800')}
${save('0xE814')}
${getAt(1,'0xE800')}
${save('0xE818')}
${getAt(2,'0xE800')}
${save('0xE81C')}
${load('0xE800')}
CALL av32_length
JP C,failed
${save('0xE820')}
${leaveStack}
${release('0xE800')}`);
  assert.ok(u32(f,0xE810)>0);
  assert.equal(u32(f,0xE814),0);
  assert.equal(u32(f,0xE818),0);
  assert.equal(u32(f,0xE81C),u32(f,0xE810));
  assert.equal(u32(f,0xE820),3);
});

test('array ensure on an active stack returns the existing element without replacing it',()=>{
  const f=run(`${newStack}
${seedIv('0xE800',0,71,'0xE808')}
${ensureAt(0,'0xE800')}
${save('0xE810')}
${load('0xE800')}
CALL av32_length
JP C,failed
${save('0xE820')}
${leaveStack}
${release('0xE800')}`);
  assert.equal(u32(f,0xE810),u32(f,0xE808));
  assert.equal(u32(f,0xE820),1);
});

test('array ensure on a plain array creates a mutable undef for an absent slot and reuses it',()=>{
  const f=run(`CALL av32_new
JP C,failed
${save('0xE800')}
${ensureAt(3,'0xE800')}
${save('0xE810')}
${ensureAt(3,'0xE800')}
${save('0xE814')}
${getAt(3,'0xE800')}
${save('0xE818')}
${load('0xE800')}
CALL av32_length
JP C,failed
${save('0xE820')}
${release('0xE800')}`);
  assert.ok(u32(f,0xE810)>0);
  assert.equal(u32(f,0xE810),u32(f,0xE814));
  assert.equal(u32(f,0xE810),u32(f,0xE818));
  assert.equal(u32(f,0xE820),4);
});

test('array ensure on a plain array returns the existing element without replacing it',()=>{
  const f=run(`CALL av32_new
JP C,failed
${save('0xE800')}
${seedIv('0xE800',0,99,'0xE808')}
${ensureAt(0,'0xE800')}
${save('0xE810')}
${load('0xE800')}
CALL av32_length
JP C,failed
${save('0xE820')}
${release('0xE800')}`);
  assert.equal(u32(f,0xE810),u32(f,0xE808));
  assert.equal(u32(f,0xE820),1);
});

test('readonly array preserves lvalue access and holes inside its length but rejects growth',()=>{
  const f=run(`CALL av32_new
JP C,failed
${save('0xE800')}
${seedIv('0xE800',2,37,'0xE808')}
${load('0xE800')}
CALL sv32_view
JP C,failed
INC HL
SET 7,(HL)
${ensureAt(1,'0xE800')}
${save('0xE810')}
${ensureAt(2,'0xE800')}
${save('0xE814')}
${getAt(0,'0xE800')}
${save('0xE818')}
${set('A32_INDEX',3)}
${load('0xE800')}
CALL av32_ensure
JP NC,failed
CP V32_E_READONLY
JP NZ,failed
${load('0xE800')}
CALL av32_length
JP C,failed
LD (0xE81C),HL
${release('0xE800')}`);
  assert.ok(u32(f,0xE810)>0);
  assert.equal(u32(f,0xE814),u32(f,0xE808));
  assert.equal(u32(f,0xE818),0);
  assert.equal(word(f.memory,0xE81C),3);
});
