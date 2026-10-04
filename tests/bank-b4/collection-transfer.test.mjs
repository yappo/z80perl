import test from 'node:test';
import assert from 'node:assert/strict';
import {allocatorFixture,word} from './fixture.mjs';
import {record,buffer,u32,storedId} from './inspect.mjs';
const options={pages:128,maxTstates:100_000_000,extraIncludes:['record.inc','vector.inc','value.inc','array.inc','hash.inc','value-copy.inc','element-alias.inc','unit.inc','code.inc','binding.inc','value-stack.inc','collection-transfer.inc']};
const load=p=>`LD HL,(${p})\nLD DE,(${p}+2)`;
const save=p=>`LD (${p}),HL\nLD (${p}+2),DE`;
const set=(p,v)=>`LD HL,${v%65536}\nLD (${p}),HL\nLD HL,${Math.floor(v/65536)}\nLD (${p}+2),HL`;
const init=`LD HL,128\nCALL mm_init\nCALL mm_small_init\nCALL buf_init\nCALL vec_init\nCALL sv32_init`;
const array=(at,val,index)=>`CALL av32_new\nJP C,failed\n${save(at)}\nLD BC,${val}\nCALL sv32_make_iv\nJP C,failed\n${save(at+8)}\n${save('A32_VALUE')}\n${set('A32_INDEX',index)}\n${load(at)}\nCALL av32_set\nJP C,failed\n${load(at+8)}\nCALL sv32_release\nJP C,failed`;
const finish=`XOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A\nHALT`;
function probe({last=0,front=0,exchange=false,before='',after='',self=false}={}){
 return allocatorFixture(`${init}\n${array(0xE800,7,last)}\n${array(0xE804,9,0)}\n${before}
LD HL,(MM_FREE_COUNT)\nLD (0xE830),HL\n${load(self?'0xE800':'0xE804')}\n${save('CT32_DONOR')}\nLD A,${front}\nLD (CT32_FRONT),A
LD IX,0x1234\nLD IY,0xABCD\n${load('0xE800')}\nCALL ${exchange?'collection32_exchange':'av32_insert_owned'}\nLD (0xE820),A\nLD (0xE824),IX\nLD (0xE826),IY\nLD HL,(MM_FREE_COUNT)\nLD (0xE832),HL
live:\nNOP\n${after}\n${load('0xE800')}\nCALL sv32_release\nJP C,failed\n${load('0xE804')}\nCALL sv32_release\nJP C,failed\n${finish}`,options);
}
const live=f=>{f.machine.advance(100_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);assert.equal(f.machine.done,false,f.machine.fault);};
const contents=(f,p)=>{const av=record(f,'V32_NAMESPACE',storedId(f,p)),v=record(f,'VC_NAMESPACE',u32(av,8));return {length:u32(v),bytes:buffer(f,u32(v,8))};};
const done=(f,error=0)=>{f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(f.memory.read(0xE820),error);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);assert.equal(word(f.memory,0xE824),0x1234);assert.equal(word(f.memory,0xE826),0xabcd);};

for(const front of [0,1])test(`private AV transfer ${front?'prepends':'appends'} owners without changing scalar IDs or refcounts`,()=>{
 const f=probe({front});live(f);assert.equal(f.memory.read(0xE820),0);
 const target=contents(f,0xE800),donor=contents(f,0xE804),ids=[u32(target.bytes),u32(target.bytes,4)];assert.equal(target.length,2);assert.equal(donor.length,0);
 assert.deepEqual(ids,front?[storedId(f,0xE80C),storedId(f,0xE808)]:[storedId(f,0xE808),storedId(f,0xE80C)]);for(const id of ids)assert.equal(u32(record(f,'V32_NAMESPACE',id),4),1);done(f);
});

test('private collection exchange swaps vectors while preserving the two collection identities',()=>{
 const f=probe({exchange:true});live(f);assert.equal(f.memory.read(0xE820),0);assert.equal(u32(contents(f,0xE800).bytes),storedId(f,0xE80C));assert.equal(u32(contents(f,0xE804).bytes),storedId(f,0xE808));done(f);
});

for(const exchange of [false,true])test(`${exchange?'exchange':'insert'} rejects an aliased donor before modifying either collection`,()=>{
 const f=probe({exchange,before:`${load('0xE804')}\nCALL sv32_retain\nJP C,failed`,after:`${load('0xE804')}\nCALL sv32_release\nJP C,failed`});live(f);assert.equal(f.memory.read(0xE820),3);assert.equal(u32(contents(f,0xE800).bytes),storedId(f,0xE808));assert.equal(u32(contents(f,0xE804).bytes),storedId(f,0xE80C));done(f,3);
});

for(const exchange of [false,true])test(`${exchange?'exchange':'insert'} rejects source equal to destination`,()=>{const f=probe({exchange,self:true});done(f,3);});

for(const at of ['0xE800','0xE804'])test(`readonly collection ${at} is rejected before any owner transfer`,()=>{
 const f=probe({before:`${load(at)}\nCALL sv32_view\nINC HL\nLD (HL),128`});done(f,10);
});

test('failed destination growth leaves both vectors and their owners unchanged',()=>{
 const f=probe({last:65535});live(f);assert.equal(f.memory.read(0xE820),1);assert.equal(word(f.memory,0xE830),word(f.memory,0xE832));const target=contents(f,0xE800),donor=contents(f,0xE804);assert.equal(target.length,65536);assert.equal(u32(target.bytes,65535*4),storedId(f,0xE808));assert.equal(donor.length,1);assert.equal(u32(donor.bytes),storedId(f,0xE80C));done(f,1);
});

test('prepending moves existing owners backward across a physical page boundary',()=>{
 const f=probe({last:1024,front:1});live(f);assert.equal(f.memory.read(0xE820),0);const target=contents(f,0xE800);assert.equal(target.length,1026);assert.equal(u32(target.bytes),storedId(f,0xE80C));assert.equal(u32(target.bytes,1025*4),storedId(f,0xE808));assert.equal(contents(f,0xE804).length,0);done(f);
});
