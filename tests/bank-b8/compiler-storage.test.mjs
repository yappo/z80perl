import test from 'node:test';
import assert from 'node:assert/strict';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
import {word} from '../bank-b4/fixture.mjs';
import {record,buffer,u32,storedId} from '../bank-b4/inspect.mjs';
import {load,save,set,finish} from '../bank-runtime/fixture.mjs';
const init=`LD HL,256\nCALL mm_init\nCALL mm_small_init\nCALL buf_init\nCALL vec_init\nCALL sv32_init\nCALL unit32_init\nCALL compile32_init`;
const setup=`${init}\nCALL unit32_new\nJP C,failed\n${save('0xE800')}\nCALL compile32_new\nJP C,failed\n${save('0xE804')}\nCALL compile32_view\nJP C,failed`;
const cleanup=`LD HL,12\nCALL exec32_map\n${load('0xE804')}\nCALL compile32_delete\nJP C,failed\n${load('0xE800')}\nCALL unit32_release\nJP C,failed`;
const fixture=body=>kernelFixture(body,{pages:256,maxTstates:200_000_000});
const pause=f=>{f.machine.advance(f.machine.options.maxTstates,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);assert.equal(f.machine.done,false,JSON.stringify(f.machine.result()));};
const free=f=>{f.machine.run();assert.equal(f.machine.exitCode,0,JSON.stringify(f.machine.result()));assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),239);};
function ids(f,offset){const unit=record(f,'U32_NAMESPACE',storedId(f,0xE800),64),v=record(f,'VC_NAMESPACE',u32(unit,offset)),bytes=buffer(f,u32(v,8));return Array.from({length:u32(v)},(_,i)=>u32(bytes,i*4));}
for(const [kind,count,offset,namespace,size] of [['op',2050,4,'O32_NAMESPACE',32],['location',1050,8,'T32_NAMESPACE',32]])test(`compiler-owned ${kind} storage spans pages, preserves high IDs and returns all allocation`,()=>{
 const f=fixture(`${setup}\n${set(namespace+'+4',0x1234fffe)}\nLD BC,${count}
next_record:\nPUSH BC\nCALL compiler32_new_${kind}\nJP C,failed\n${save('0xE808')}\nPOP BC\nDEC BC\nLD A,B\nOR C\nJP NZ,next_record
live:\nNOP\n${cleanup}\n${finish}`);
 pause(f);const entries=ids(f,offset);assert.equal(entries.length,count);for(let i=0;i<count;i++){
  assert.equal(entries[i],0x1234fffe+i);const r=record(f,namespace,entries[i],size);assert.equal(u32(r,kind==='op'?28:0),kind==='op'?i:storedId(f,0xE800));
 }free(f);
});

test('compiler location and OP caches observe generic append and stay separate across compiler pages',()=>{
 const f=fixture(`${setup}\nCALL compiler32_new_op\nJP C,failed\n${save('0xE808')}
${load('0xE800')}\nCALL unit32_new_op\nJP C,failed\n${save('0xE80C')}
${load('0xE800')}\nCALL compile32_new\nJP C,failed\n${save('0xE810')}\nCALL compile32_view\nJP C,failed
CALL compiler32_new_op\nJP C,failed\n${save('0xE814')}\nCALL compiler32_new_location\nJP C,failed
${load('0xE804')}\nCALL compile32_view\nJP C,failed\nCALL compiler32_new_op\nJP C,failed\n${save('0xE818')}
CALL compiler32_new_location\nJP C,failed\nlive:\nNOP
LD HL,12\nCALL exec32_map\n${load('0xE810')}\nCALL compile32_delete\nJP C,failed\n${cleanup}\n${finish}`);
 pause(f);assert.deepEqual(ids(f,4),[0xE808,0xE80C,0xE814,0xE818].map(at=>storedId(f,at)));assert.equal(ids(f,8).length,2);free(f);
});

test('compiler record growth failure keeps the prior vector and releases the unpublished record',()=>{
 const f=fixture(`${setup}\nLD BC,16
fill_vector:\nPUSH BC\nCALL compiler32_new_op\nJP C,failed\nPOP BC\nDEC BC\nLD A,B\nOR C\nJR NZ,fill_vector
${set('BF_NAMESPACE+4',0)}\nCALL compiler32_new_op\nOUT (0xF0),A\nlive:\nNOP\n${cleanup}\n${finish}`);
 pause(f);assert.deepEqual(f.machine.stdout,[7]);assert.equal(ids(f,4).length,16);assert.equal(storedId(f,f.symbols.O32_NAMESPACE+8),16);free(f);
});
