import test from 'node:test';
import assert from 'node:assert/strict';
import {program,run,load,save,set} from '../bank-runtime/fixture.mjs';
import {record,u32,storedId} from '../bank-b4/inspect.mjs';
const before=`${load('0xE804')}\nCALL exec32_view\nLD BC,32767\nCALL sv32_make_iv\nJP C,failed\n${save('0xE830')}\n${save('C32_VALUE')}\n${load('0xEB00')}\n${save('C32_BINDING')}\n${load('X32_PAD_ID')}\nCALL pad32_set\nJP C,failed\n${load('0xE830')}\nCALL sv32_release\nJP C,failed\n${set('V32_NAMESPACE+4',0)}\nLD HL,12\nCALL exec32_map`;
for(const [kind,flags,expected,error] of [[13,0,32768,0],[14,0,32766,0],[13,2,32768,0],[14,2,32766,0],[13,4,32768,0],[13,6,32767,7]])test(`IV update ${kind}/${flags} preserves identity and uses no replacement SV`,()=>{
 const f=program([],[{kind,binding:0,flags},...(flags&12?[{kind:29}]:[]),{kind:24}],{bindingRows:[{name:'$x'}],before});
 f.machine.advance(100_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);
 assert.equal(f.machine.done,false);assert.equal(f.memory.read(0xE820),error);
 const value=record(f,'V32_NAMESPACE',storedId(f,0xE830));assert.equal(value[0],expected>32767?15:1);assert.equal(value[1],0);assert.equal(u32(value,8),expected);assert.equal(u32(value,4),1);
 run(f,error);
});
