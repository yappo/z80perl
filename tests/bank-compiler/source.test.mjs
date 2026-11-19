import test from 'node:test';
import assert from 'node:assert/strict';
import {load,set,finish} from '../bank-runtime/fixture.mjs';
import {storedId} from '../bank-b4/inspect.mjs';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
import {fixture,run,sourceUnit} from './fixture.mjs';
const read=`read_next:\nCALL source32_take\nJR C,read_done\nOUT (0xF0),A\nJR read_next\nread_done:\nLD (0xE820),A\nLD A,(CC32_ERRNO)\nLD (0xE821),A`;
for(const length of [0,1,4095,4096,4097,65535,65536,65537])test(`source byte reader consumes ${length} bytes and retains u32 positions`,()=>{
 const f=fixture({length,byte:65,...(length?{tailByte:10}:{})},read);run(f);assert.equal(f.machine.stdout.length,length);if(length){assert.equal(f.machine.stdout.at(-1),10);assert.ok(f.machine.stdout.slice(0,-1).every(b=>b===65));}assert.equal(storedId(f,0xE840),length);assert.equal(storedId(f,0xE844),length?2:1);assert.equal(storedId(f,0xE848),1);assert.equal(f.memory.read(0xE820),0);assert.equal(f.memory.read(0xE821),0);
});
test('Source preparation rewinds before lexing and tracks CRLF as one line break',()=>{const f=fixture('a\r\nb\t','CALL source32_prepare\nJP C,failed\n'+read);run(f);assert.equal(Buffer.from(f.machine.stdout).toString(),'a\r\nb\t');assert.equal(storedId(f,0xE844),2);assert.equal(storedId(f,0xE848),3);});
for(const byte of [0,1,8,11,12,31,127,128,255])test(`source preparation retains byte ${byte} for context-sensitive lexing`,()=>{
 const input='# '+String.fromCharCode(byte),f=fixture(input,'CALL source32_prepare\nJP C,failed\n'+read);run(f);assert.deepEqual(f.machine.stdout,[35,32,byte]);assert.equal(storedId(f,0xE840),3);assert.equal(storedId(f,0xE844),1);assert.equal(storedId(f,0xE848),4);
});
test('source cache restores a deliberately changed window and repeated peek does not consume',()=>{
 const body=`CALL source32_peek\nJP C,failed\nOUT (0xF0),A\nLD A,7\nOUT (0x8C),A\nCALL source32_peek\nJP C,failed\nOUT (0xF0),A\nIN A,(0x8C)\nLD (0xE822),A\nLD A,6\nOUT (0x8C),A\n${read}`;
 const f=fixture('ab',body);run(f);assert.equal(Buffer.from(f.machine.stdout).toString(),'aaab');assert.equal(f.memory.read(0xE822),7);assert.equal(storedId(f,0xE840),2);
});
test('compiler input stays alive after the unit drops its source owner',()=>{const f=fixture('retained',read,{forget:true});run(f);assert.equal(Buffer.from(f.machine.stdout).toString(),'retained');});
for(const [input,field] of [['\n','CC32_LINE'],['x','CC32_COLUMN']])test(`${field} refuses u32 wrap while preserving the failing counter`,()=>{
 const f=fixture(input,`${set(field,0xffffffff)}\nCALL source32_take\nOUT (0xF0),A`);run(f);assert.deepEqual(f.machine.stdout,[8]);assert.equal(storedId(f,field==='CC32_LINE'?0xE844:0xE848),0xffffffff);
});
test('source position beyond the retained buffer is a checked fault rather than EOF',()=>{
 const f=fixture('x',`${set('CC32_POSITION',2)}\nCALL source32_peek\nOUT (0xF0),A`);run(f);assert.deepEqual(f.machine.stdout,[3]);
});

for(const [namespace,budget] of [['CC32_NAMESPACE',0],['VC_NAMESPACE',0],['VC_NAMESPACE',1]])test(`failed compiler creation releases its retained source after ${budget} available ${namespace} identities`,()=>{
 const f=kernelFixture(`${sourceUnit('owned input')}\n${set(namespace+'+4',budget?0x100000000-budget:0)}\n${load('0xE800')}\nCALL compile32_new\nJR C,expected_failure\nCALL compile32_delete\nLD A,99\nJP failed\nexpected_failure:\nOUT (0xF0),A\n${load('0xE800')}\nCALL unit32_release\nJP C,failed\n${finish}`);run(f);assert.deepEqual(f.machine.stdout,[7]);
});
