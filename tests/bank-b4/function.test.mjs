import test from 'node:test';
import assert from 'node:assert/strict';
import {allocatorFixture,word} from './fixture.mjs';
import {record,buffer,u32,storedId} from './inspect.mjs';
import {load,save,set} from '../bank-runtime/fixture.mjs';
const options={pages:128,maxTstates:300_000_000,extraIncludes:['record.inc','vector.inc','value.inc','array.inc','hash.inc','value-copy.inc','element-alias.inc','unit.inc','code.inc','binding.inc','value-stack.inc']};
const init=`LD HL,128\nCALL mm_init\nCALL mm_small_init\nCALL buf_init\nCALL vec_init\nCALL sv32_init\nCALL unit32_init\n${set('FN32_NAME',0)}\n${set('FN32_PARENT',0)}\n${set('C32_ENTRY',0)}\n${set('C32_FUNCTION',0)}\nLD A,1\nLD (FN32_FLAGS),A`;
const checked='JP C,failed';
const finish='XOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A\nHALT';
const release=(p,kind='unit32')=>`${load(p)}\nCALL ${kind}_release\n${checked}`;
const unit=p=>`CALL unit32_new\n${checked}\n${save(p)}`;
const op=(u,p)=>`${load(u)}\nCALL unit32_new_op\n${checked}\n${save(p)}`;
const fn=(u,p)=>`${load(u)}\nCALL function32_new\n${checked}\n${save(p)}`;
const define=(f,e,r=e)=>`${load(e)}\n${save('FN32_ENTRY')}\n${load(r)}\n${save('FN32_ROOT')}\n${set('FN32_LOCATION',0)}\n${load(f)}\nCALL function32_define`;
const live=f=>{f.machine.advance(300_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);assert.equal(f.machine.done,false,f.machine.fault);};
const free=f=>{f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);for(const ns of ['U32_NAMESPACE','O32_NAMESPACE','T32_NAMESPACE','B32_NAMESPACE','FN32_NAMESPACE','VC_NAMESPACE','V32_NAMESPACE','BF_NAMESPACE'])assert.equal(storedId(f,f.symbols[ns]+8),0,ns);};
const functionRecord=(f,p=0xE904)=>record(f,'FN32_NAMESPACE',storedId(f,p),64);
const probe=body=>allocatorFixture(body,options);

for(const id of [1,65536,0x80010000])test(`a function definition keeps full ID ${id} and its unit owns its metadata`,()=>{
 const f=probe(`${init}\n${unit('0xE900')}\n${set('FN32_NAMESPACE+4',id)}\n${fn('0xE900','0xE904')}\n${op('0xE900','0xE908')}\n${op('0xE900','0xE90C')}\n${define('0xE904','0xE908','0xE90C')}\n${checked}\nlive:\nNOP\n${release('0xE900')}\n${finish}`);
 live(f);assert.equal(storedId(f,0xE904),id);const d=functionRecord(f);assert.equal(u32(d),storedId(f,0xE900));assert.equal(u32(d,12),storedId(f,0xE908));assert.equal(u32(d,16),storedId(f,0xE90C));assert.equal(d[24],9);assert.equal(u32(record(f,'U32_NAMESPACE',storedId(f,0xE900),64)),1);free(f);
});

test('named function retains its persistent name and definition location after source owners are released',()=>{
 const f=probe(`${init}\n${unit('0xE900')}\nLD HL,3\nLD DE,0\nCALL buf_new\n${checked}\n${save('0xE908')}\n${save('FN32_NAME')}\nXOR A\nLD (FN32_FLAGS),A\n${fn('0xE900','0xE904')}\n${release('0xE908','buf')}\n${op('0xE900','0xE90C')}\n${load('0xE900')}\nCALL unit32_new_location\n${checked}\n${save('0xE910')}\n${save('FN32_LOCATION')}\n${load('0xE90C')}\n${save('FN32_ENTRY')}\n${save('FN32_ROOT')}\n${load('0xE904')}\nCALL function32_define\n${checked}\nlive:\nNOP\n${release('0xE900')}\n${finish}`);
 live(f);const d=functionRecord(f);assert.equal(u32(d,4),storedId(f,0xE908));assert.equal(u32(d,36),storedId(f,0xE910));assert.equal(u32(record(f,'BF_NAMESPACE',storedId(f,0xE908))),1);free(f);
});

test('child functions borrow their same-unit parent without creating an owner cycle',()=>{
 const f=probe(`${init}\n${unit('0xE900')}\n${fn('0xE900','0xE904')}\n${load('0xE904')}\n${save('FN32_PARENT')}\n${fn('0xE900','0xE908')}\nlive:\nNOP\n${release('0xE900')}\n${finish}`);
 live(f);assert.equal(u32(functionRecord(f,0xE908),8),storedId(f,0xE904));assert.equal(u32(record(f,'U32_NAMESPACE',storedId(f,0xE900),64)),1);free(f);
});

test('a foreign-unit parent is rejected before allocating function metadata',()=>{
 const f=probe(`${init}\n${unit('0xE900')}\n${fn('0xE900','0xE904')}\n${unit('0xE908')}\n${load('0xE904')}\n${save('FN32_PARENT')}\n${load('0xE908')}\nCALL function32_new\nLD (0xE820),A\nlive:\nNOP\n${release('0xE900')}\n${release('0xE908')}\n${finish}`);
 live(f);assert.equal(f.memory.read(0xE820),3);assert.equal(storedId(f,f.symbols.FN32_NAMESPACE+8),1);assert.equal(u32(record(f,'U32_NAMESPACE',storedId(f,0xE908),64),20),0);free(f);
});

for(const which of ['entry','root','location'])test(`function completion rejects a foreign ${which} and preserves its previous body`,()=>{
 const f=probe(`${init}\n${unit('0xE900')}\n${fn('0xE900','0xE904')}\n${op('0xE900','0xE908')}\n${define('0xE904','0xE908')}\n${checked}\n${unit('0xE90C')}\n${op('0xE90C','0xE910')}\n${load('0xE90C')}\nCALL unit32_new_location\n${checked}\n${save('0xE914')}
${load(which==='location'?'0xE914':'0xE910')}\n${save(which==='entry'?'FN32_ENTRY':which==='root'?'FN32_ROOT':'FN32_LOCATION')}\n${load('0xE904')}\nCALL function32_define\nLD (0xE820),A\nlive:\nNOP\n${release('0xE900')}\n${release('0xE90C')}\n${finish}`);
 live(f);assert.equal(f.memory.read(0xE820),3);const d=functionRecord(f);assert.equal(u32(d,12),storedId(f,0xE908));assert.equal(u32(d,16),storedId(f,0xE908));assert.equal(u32(d,36),0);free(f);
});

const binding=(unit,at,flags=0)=>`LD HL,1\nLD DE,0\nCALL buf_new\n${checked}\n${save('0xE91C')}\n${save('B32_NAME')}\n${set('B32_SCOPE',1)}\n${set('B32_FUNCTION',0)}\nLD A,${flags}\nLD (B32_FLAGS),A\n${load(unit)}\nCALL binding32_new\n${checked}\n${save(at)}\n${release('0xE91C','buf')}`;
test('capture metadata keeps unique binding IDs without creating or owning live lexical values',()=>{
 const f=probe(`${init}\n${unit('0xE900')}\n${fn('0xE900','0xE904')}\n${set('B32_NAMESPACE+4',0x12340001)}\n${binding('0xE900','0xE908')}\n${load('0xE908')}\n${save('FN32_BINDING')}\n${load('0xE904')}\nCALL function32_capture_add\n${checked}\n${load('0xE904')}\nCALL function32_capture_add\nLD (0xE820),A\nlive:\nNOP\n${release('0xE900')}\n${finish}`);
 live(f);assert.equal(f.memory.read(0xE820),6);const d=functionRecord(f),v=record(f,'VC_NAMESPACE',u32(d,20));assert.equal(u32(v),1);assert.equal(u32(buffer(f,u32(v,8))),0x12340001);assert.equal(storedId(f,f.symbols.V32_NAMESPACE+8),1);free(f);
});
for(const bad of ['global','foreign','arguments'])test(`capture rejects a ${bad} binding before expanding its vector`,()=>{
 const f=probe(`${init}\n${unit('0xE900')}\n${fn('0xE900','0xE904')}\n${unit('0xE908')}\n${binding(bad==='foreign'?'0xE908':'0xE900','0xE90C',bad==='global'?1:bad==='arguments'?10:0)}\n${load('0xE90C')}\n${save('FN32_BINDING')}\n${load('0xE904')}\nCALL function32_capture_add\nLD (0xE820),A\nlive:\nNOP\n${release('0xE900')}\n${release('0xE908')}\n${finish}`);
 live(f);assert.equal(f.memory.read(0xE820),3);assert.equal(u32(record(f,'VC_NAMESPACE',u32(functionRecord(f),20))),0);free(f);
});

test('a CV retains function metadata, OPs and names through its unit after the unit caller leaves',()=>{
 const f=probe(`${init}\n${unit('0xE900')}\n${fn('0xE900','0xE904')}\n${op('0xE900','0xE908')}\n${define('0xE904','0xE908')}\n${checked}\n${load('0xE904')}\nCALL cv32_from_function\n${checked}\n${save('0xE90C')}\n${release('0xE900')}\nlive:\nNOP\n${release('0xE90C','sv32')}\n${finish}`);
 live(f);assert.equal(u32(record(f,'V32_NAMESPACE',storedId(f,0xE90C)),20),storedId(f,0xE904));assert.equal(u32(record(f,'U32_NAMESPACE',storedId(f,0xE900),64)),1);free(f);
});
test('an incomplete function does not create a CV or retain the unit',()=>{
 const f=probe(`${init}\n${unit('0xE900')}\n${fn('0xE900','0xE904')}\n${load('0xE904')}\nCALL cv32_from_function\nLD (0xE820),A\nlive:\nNOP\n${release('0xE900')}\n${finish}`);live(f);assert.equal(f.memory.read(0xE820),5);assert.equal(storedId(f,f.symbols.V32_NAMESPACE+8),1);assert.equal(u32(record(f,'U32_NAMESPACE',storedId(f,0xE900),64)),1);free(f);
});

for(const repeat of [false,true])test(`completed definitions follow publication order, independent of allocation (repeat=${repeat})`,()=>{
 const f=probe(`${init}\n${unit('0xE900')}\n${fn('0xE900','0xE904')}\n${fn('0xE900','0xE908')}\n${fn('0xE900','0xE90C')}\n${op('0xE900','0xE910')}
${define('0xE90C','0xE910')}\n${checked}\n${define('0xE904','0xE910')}\n${checked}\n${define('0xE908','0xE910')}\n${checked}
${repeat?define('0xE90C','0xE910')+'\n'+checked:''}\nlive:\nNOP\n${release('0xE900')}\n${finish}`);
 live(f);const unitBytes=record(f,'U32_NAMESPACE',storedId(f,0xE900),64),ids=[];
 for(let id=u32(unitBytes,44);id;){assert.ok(!ids.includes(id),'publication chain must not cycle');ids.push(id);id=u32(record(f,'FN32_NAMESPACE',id,64),40);}
 assert.deepEqual(ids,[storedId(f,0xE908),storedId(f,0xE904),storedId(f,0xE90C)]);assert.equal(u32(unitBytes),1);free(f);
});

for(const namespace of ['VC_NAMESPACE','FN32_NAMESPACE'])test(`function allocation failure in ${namespace} leaves no unpublished vector or name owner`,()=>{
 const f=probe(`${init}\n${unit('0xE900')}\nLD HL,1\nLD DE,0\nCALL buf_new\n${checked}\n${save('0xE908')}\n${save('FN32_NAME')}\nXOR A\nLD (FN32_FLAGS),A\n${set(namespace+'+4',0)}\n${load('0xE900')}\nCALL function32_new\nLD (0xE820),A\nlive:\nNOP\n${release('0xE900')}\n${release('0xE908','buf')}\n${finish}`);live(f);assert.equal(f.memory.read(0xE820),7);assert.equal(u32(record(f,'U32_NAMESPACE',storedId(f,0xE900),64),20),0);assert.equal(u32(record(f,'BF_NAMESPACE',storedId(f,0xE908))),1);free(f);
});
