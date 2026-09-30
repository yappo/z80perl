import test from 'node:test';
import assert from 'node:assert/strict';
import {kernelFixture as allocatorFixture} from '../bank-b4/kernel-fixture.mjs';
import {word} from '../bank-b4/fixture.mjs';
import {record,buffer,u32,storedId} from '../bank-b4/inspect.mjs';
import {options,init,load,save,set,finish,value} from './fixture.mjs';
const unit=`CALL unit32_new\nJP C,failed\n${save('0xE800')}`;
const name=`${value('$x')}\nJP C,failed\n${save('0xE818')}\nCALL sv32_view\nCALL sv32_payload_id\n${save('B32_NAME')}\n${save('0xE804')}\n${set('B32_SCOPE',65537)}\n${set('B32_FUNCTION',0)}\nXOR A\nLD (B32_FLAGS),A`;
const create=`${load('0xE800')}\nCALL binding32_new\nJP C,failed\n${save('0xE808')}`;
const release=p=>`${load(p)}\nCALL sv32_release\nJP C,failed`;
const endUnit=`${load('0xE800')}\nCALL unit32_release\nJP C,failed\n${finish}`;
const live=f=>{f.machine.advance(100_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);assert.equal(f.machine.done,false,f.machine.fault);};
const done=f=>{f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);for(const ns of ['B32_NAMESPACE','U32_NAMESPACE','V32_NAMESPACE','VC_NAMESPACE','BF_NAMESPACE'])assert.equal(storedId(f,f.symbols[ns]+8),0,ns);};

test('unit-owned binding metadata retains names without creating runtime lexical SVs',()=>{
  const f=allocatorFixture(`${init}\n${unit}\n${name}\n${create}\n${release('0xE818')}
live:\nNOP\n${endUnit}`,options);
  live(f);assert.equal(storedId(f,f.symbols.V32_NAMESPACE+8),1,'only the unit constants AV exists');
  const b=record(f,'B32_NAMESPACE',storedId(f,0xE808));assert.equal(u32(b),storedId(f,0xE804));assert.equal(u32(b,4),65537);assert.equal(u32(b,16),storedId(f,0xE800));assert.equal(u32(b,20),0);
  assert.equal(Buffer.from(buffer(f,storedId(f,0xE804))).toString(),'$x');assert.equal(u32(record(f,'BF_NAMESPACE',storedId(f,0xE804))),1);done(f);
});

test('300 bindings share a name owner and span ID-directory leaves without allocating 300 values',()=>{
  const f=allocatorFixture(`${init}\n${unit}\n${name}\nLD BC,300
binding_loop:\nPUSH BC\n${create}\nPOP BC\nDEC BC\nLD A,B\nOR C\nJP NZ,binding_loop
${release('0xE818')}\nlive:\nNOP\n${endUnit}`,options);
  live(f);assert.equal(storedId(f,f.symbols.B32_NAMESPACE+8),300);assert.equal(storedId(f,f.symbols.V32_NAMESPACE+8),1);
  assert.equal(u32(record(f,'BF_NAMESPACE',storedId(f,0xE804))),300);const b=record(f,'B32_NAMESPACE',storedId(f,0xE808));assert.equal(u32(b,20),299);done(f);
});

test('binding ID exhaustion preserves an existing unit table and its name owners',()=>{
  const f=allocatorFixture(`${init}\n${unit}\n${name}\n${set('B32_NAMESPACE+4',0xffffffff)}\n${create}
LD HL,(MM_FREE_COUNT)\nLD (0xE820),HL\n${load('0xE800')}\nCALL binding32_new\nOUT (0xF0),A\nLD HL,(MM_FREE_COUNT)\nLD (0xE822),HL
${release('0xE818')}\nlive:\nNOP\n${endUnit}`,options);
  live(f);assert.deepEqual(f.machine.stdout,[7]);assert.equal(word(f.memory,0xE820),word(f.memory,0xE822));assert.equal(storedId(f,0xE808),0xffffffff);
  assert.equal(u32(record(f,'BF_NAMESPACE',storedId(f,0xE804))),1);const u=record(f,'U32_NAMESPACE',storedId(f,0xE800)),v=record(f,'VC_NAMESPACE',u32(u,16));assert.equal(u32(v),1);done(f);
});

test('first-binding allocation failure leaves the unit without an unpublished metadata vector',()=>{
  const f=allocatorFixture(`${init}\n${unit}\n${name}\n${set('B32_NAMESPACE+4',0)}
LD HL,(MM_FREE_COUNT)\nLD (0xE820),HL\n${load('0xE800')}\nCALL binding32_new\nOUT (0xF0),A\nLD HL,(MM_FREE_COUNT)\nLD (0xE822),HL
${release('0xE818')}\nlive:\nNOP\n${endUnit}`,options);
  live(f);assert.deepEqual(f.machine.stdout,[7]);assert.equal(word(f.memory,0xE820),word(f.memory,0xE822));assert.equal(u32(record(f,'U32_NAMESPACE',storedId(f,0xE800)),16),0);assert.equal(storedId(f,f.symbols.BF_NAMESPACE+8),0);done(f);
});

test('pad lookup stores high binding IDs sparsely and keeps the existing scalar identity',()=>{
  const f=allocatorFixture(`${init}\nCALL pad32_new\nJP C,failed\n${save('0xE800')}
${set('C32_BINDING',0xfffffffe)}\n${load('0xE800')}\nCALL pad32_get\nJP C,failed\n${save('0xE810')}
${load('0xE800')}\nCALL pad32_ensure\nJP C,failed\n${save('0xE804')}
${load('0xE800')}\nCALL pad32_ensure\nJP C,failed\n${save('0xE808')}
live:\nNOP\n${release('0xE800')}\n${finish}`,options);
  live(f);assert.equal(storedId(f,0xE810),0);assert.equal(storedId(f,0xE804),storedId(f,0xE808));const pad=record(f,'V32_NAMESPACE',storedId(f,0xE800)),v=record(f,'VC_NAMESPACE',u32(pad,8));assert.equal(u32(v),1);assert.equal(u32(buffer(f,u32(v,8))),0xfffffffe);assert.equal(u32(record(f,'V32_NAMESPACE',storedId(f,0xE804)),4),1);done(f);
});
