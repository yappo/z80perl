import test from 'node:test';
import assert from 'node:assert/strict';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
import {StorageDevice,PerlComputer} from '../../build/bank/tools.mjs';
import {formatMedia,inspectMedia} from '../../tools/m45/media.mjs';
import {inspectBankRecords,checkBankOwnership,readU32} from '../../tools/shared/bank-inspect.mjs';
const init='LD HL,128\nCALL mm_init\nCALL mm_small_init\nCALL buf_init\nCALL vec_init\nCALL sv32_init\nCALL unit32_init\nCALL binding32_init\nCALL function32_init\nCALL exec32_init\nCALL compile32_init\nCALL io46_new\nJP C,failed\nLD (0xE880),HL\nLD (0xE882),DE';
const invoke=n=>`LD HL,(0xE880)\nLD DE,(0xE882)\nLD A,${n}\nCALL io46_operation\nJP C,failed`;
const open=`LD HL,0xC800\nLD (IO46_POINTER),HL\nLD HL,4\nLD (IO46_COUNT),HL\nLD A,15\nLD (IO46_MODE),A\n${invoke(0)}`;
const transfer=n=>`LD HL,0x6000\nLD (IO46_POINTER),HL\nLD HL,4\nLD (IO46_COUNT),HL\n${invoke(n)}`;
function fixture(body,options={}){const f=kernelFixture(init+'\n'+body+'\nXOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A\nHALT',{storage:new StorageDevice(formatMedia(options.files??[])),...options});f.memory.load(12,0x800,Buffer.from('file'));f.memory.load(6,0,Uint8Array.of(0,255,65,66));return f;}
function finish(f){f.machine.run();assert.equal(f.machine.termination,'normal',JSON.stringify(f.machine.result()));return f;}
test('managed IO retains file position across calls and restores window mappings',()=>{
 const f=finish(fixture(open+'\n'+transfer(3)+'\n'+invoke(5)+'\nLD (0xE884),HL'));
 assert.deepEqual(inspectMedia(f.machine.storage.bytes).files[0].bytes,Uint8Array.of(0,255,65,66));assert.equal(f.memory.read(0xe884),4);
 const records=inspectBankRecords(f.memory,f.symbols),id=readU32(f.memory.peekCpu(0xe880,4)),sv=records.get('V32',id),state=records.buffer(readU32(sv,8));assert.equal(sv[0],24);assert.equal(readU32(state,4),4);assert.equal(state[8],15);
 assert.equal(f.memory.mapping[5],5);assert.equal(f.memory.mapping[13],13);
 assert.deepEqual(checkBankOwnership(f.memory,f.symbols,{valueRoots:[id]}).problems,[]);
});
test('close is shared by references to the same IO object',()=>{
 const f=fixture(open+'\n'+invoke(1)+'\n'+transfer(2));f.machine.run();assert.equal(f.machine.exitCode,9);
});
test('seek and read use the saved open description',()=>{
 const f=finish(fixture(open+'\n'+transfer(3)+'\nLD HL,0\nLD (IO46_POSITION),HL\nLD (IO46_POSITION+2),HL\n'+invoke(4)+'\nLD HL,0x6010\nLD (IO46_POINTER),HL\nLD HL,4\nLD (IO46_COUNT),HL\n'+invoke(2)));
 assert.deepEqual(f.memory.peekCpu(0x6010,4),Uint8Array.of(0,255,65,66));
});
test('last IO owner frees the descriptor buffer',()=>{
 const f=finish(fixture(open+'\nLD HL,(0xE880)\nLD DE,(0xE882)\nCALL sv32_retain\nCALL sv32_release\nCALL sv32_release\nJP C,failed'));
 const records=inspectBankRecords(f.memory,f.symbols);assert.equal(records.all.get('V32').size,0);assert.equal(records.all.get('BF').size,0);
});
test('IO failure returns the workspace page and leaves the medium unchanged',()=>{
 const f=fixture('LD HL,0xC800\nLD (IO46_POINTER),HL\nLD HL,4\nLD (IO46_COUNT),HL\nLD A,1\nLD (IO46_MODE),A\n'+invoke(0));const before=f.machine.storage.bytes.slice();f.machine.run();assert.equal(f.machine.exitCode,2);assert.deepEqual(f.machine.storage.bytes,before);assert.equal(f.memory.mapping[5],5);assert.equal(f.memory.read(f.symbols.IO46_SYSTEM),0);
});
test('machine snapshot resumes inside managed IO transfer without repeated bytes',()=>{
 const f=fixture(open+'\n'+transfer(3));let saved;
 while(!f.machine.done){f.machine.advance(1000);if(!saved&&f.machine.storage.address>1024){while(f.machine.cpu.getState().queueDepth)f.machine.advance(1);saved=f.machine.snapshot();}}
 assert(saved);const resumed=PerlComputer.restore(saved);resumed.run();assert.deepEqual(resumed.result(),f.machine.result());assert.deepEqual(resumed.storage.bytes,f.machine.storage.bytes);
});
