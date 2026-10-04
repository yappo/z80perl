import test from 'node:test';
import assert from 'node:assert/strict';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
import {word} from '../bank-b4/fixture.mjs';
import {record,buffer,u32,storedId} from '../bank-b4/inspect.mjs';
import {load,save,set,finish} from '../bank-runtime/fixture.mjs';
const init=pages=>`LD HL,${pages}\nCALL mm_init\nCALL mm_small_init\nCALL buf_init\nCALL vec_init\nCALL sv32_init\nCALL unit32_init\nCALL compile32_init`;
const unit=`CALL unit32_new\nJP C,failed\n${save('0xE800')}`;
const context=`${load('0xE800')}\nCALL compile32_new\nJP C,failed\n${save('0xE804')}\n${load('0xE800')}\nCALL unit32_release\nJP C,failed\n${load('0xE804')}\nCALL compile32_view\nJP C,failed`;
const doneContext=`LD HL,12\nCALL exec32_map\n${load('0xE804')}\nCALL compile32_delete\nJP C,failed`;
const fixture=(body,options={})=>kernelFixture(`${init(options.pages??128)}\n${body}\n${finish}`,{pages:128,maxTstates:150_000_000,...options});
const live=f=>{f.machine.advance(f.machine.options.maxTstates,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);assert.equal(f.machine.done,false,JSON.stringify(f.machine.result()));};
const free=f=>{f.machine.run();assert.equal(f.machine.exitCode,0,JSON.stringify(f.machine.result()));assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),f.memory.profile.ranges[0].count-17);assert.equal(f.memory.mapping[12],12);for(const n of ['CC32_NAMESPACE','U32_NAMESPACE','VC_NAMESPACE','V32_NAMESPACE','BF_NAMESPACE'])assert.equal(storedId(f,f.symbols[n]+8),0,n);};


// The compiler owns inline frames until the seventeenth push promotes them.
function parserFrames(f){
 const ctx=record(f,'CC32_NAMESPACE',storedId(f,0xE804)),state=f.memory.peekPhysical(ctx[0]|ctx[1]<<8,0,4096);
 if(!state[0x842])return {count:u32(state,0x810),bytes:state.slice(0xe00)};
 const v=record(f,'VC_NAMESPACE',u32(ctx,8));return {count:u32(v),bytes:buffer(f,u32(v,8))};
}

test('compiler state retains its unit and stores full-width semantic fields independently of CPU addresses',()=>{
 const fields=[0x80010001,0x80020002,0xfedcba98,65537,0x12345678,0xabcd1234,0xffffffff];
 const f=fixture(`${unit}\nLD IX,0x1234\nLD IY,0xABCD\n${context}\n${fields.map((v,i)=>set('CC32_SEM+'+i*4,v)).join('\n')}\nLD HL,406\nCALL compile32_push\nJP C,failed\nLD (0xE824),IX\nLD (0xE826),IY\nlive:\nNOP\n${doneContext}`);
 live(f);const {count,bytes}=parserFrames(f);assert.equal(count,2);assert.equal(bytes[32]|bytes[33]<<8,406);for(let i=0;i<7;i++)assert.equal(u32(bytes,36+i*4),fields[i]);assert.equal(u32(record(f,'U32_NAMESPACE',storedId(f,0xE800))),1);assert.equal(word(f.memory,0xE824),0x1234);assert.equal(word(f.memory,0xE826),0xabcd);free(f);
});
for(const count of [3,15,16,17,300])test(`parser frame vector grows by ${count} frames without a fixed CPU stack`,()=>{
 const f=fixture(`${unit}\n${context}\nLD BC,${count}\nframes:\nPUSH BC\nLD H,B\nLD L,C\nLD (CC32_SEM),HL\nLD HL,400\nCALL compile32_push\nJP C,failed\nPOP BC\nDEC BC\nLD A,B\nOR C\nJR NZ,frames\nlive:\nNOP\n${doneContext}`);
 live(f);const {count:frames,bytes}=parserFrames(f);assert.equal(frames,count+1);assert.equal(u32(bytes,36),count);assert.equal(u32(bytes,count*32+4),1);free(f);assert.ok(0xfffe-f.machine.minSp<100);console.log(JSON.stringify({parserFrames:count+1,cpuStackBytes:0xfffe-f.machine.minSp,tstates:f.machine.cpu.getState().tstates}));
});
test('reduction copies a RHS frame, removes it, and restores the predecessor state',()=>{
 const f=fixture(`${unit}\n${context}\n${set('CC32_SEM',0x12340001)}\nLD HL,300\nCALL compile32_push\nJP C,failed\n${set('CC32_SEM',0x56780002)}\nLD HL,301\nCALL compile32_push\nJP C,failed\nLD HL,1\nCALL compile32_reduce_begin\nJP C,failed\nLD HL,0\nCALL compile32_rhs\nJP C,failed\nLD DE,0xE840\nLD BC,32\nLDIR\nCALL compile32_reduce_end\nJP C,failed\nLD HL,(CC32_STATE)\nLD (0xE820),HL\n${set('CC32_SEM',0x9abc0003)}\nLD HL,302\nCALL compile32_push\nJP C,failed\nlive:\nNOP\n${doneContext}`);
 live(f);assert.equal(word(f.memory,0xE820),300);assert.equal(word(f.memory,0xE840),301);assert.equal(storedId(f,0xE844),0x56780002);const {count,bytes}=parserFrames(f);assert.equal(count,3);assert.equal(u32(bytes,68),0x9abc0003);free(f);
});
for(const body of ['LD HL,1\nCALL compile32_reduce_begin','CALL compile32_reduce_end','LD HL,0\nCALL compile32_reduce_begin\nLD HL,0\nCALL compile32_rhs'])test(`invalid parser stack access preserves state0: ${body.split('\n').at(-1)}`,()=>{
 const f=fixture(`${unit}\n${context}\n${body}\nOUT (0xF0),A\nlive:\nNOP\n${doneContext}`);live(f);assert.deepEqual(f.machine.stdout,[28]);assert.equal(parserFrames(f).count,1);free(f);
});
test('an empty reduction retains the initial parser state',()=>{const f=fixture(`${unit}\n${context}\nLD HL,0\nCALL compile32_reduce_begin\nJP C,failed\nCALL compile32_reduce_end\nJP C,failed\n${doneContext}`);free(f);});
for(const name of ['CC32_NAMESPACE','VC_NAMESPACE'])for(const budget of name==='CC32_NAMESPACE'?[0]:[0,1])test(`compiler creation rolls back after ${budget} available ${name} identities`,()=>{
 const f=fixture(`${unit}\n${set(name+'+4',budget?0x100000000-budget:0)}\n${load('0xE800')}\nCALL compile32_new\nOUT (0xF0),A\n${load('0xE800')}\nCALL unit32_release\nJP C,failed`);free(f);assert.deepEqual(f.machine.stdout,[7]);
});
for(const pages of [18,19,20,21,22,23,24,25,26,28])test(`compiler creation releases partial allocation with ${pages} physical RAM pages`,()=>{
 const f=fixture(`CALL unit32_new\nJR C,capacity_done\n${save('0xE800')}\nCALL compile32_new\nJR C,capacity_unit\nCALL compile32_delete\nJP C,failed\ncapacity_unit:\n${load('0xE800')}\nCALL unit32_release\nJP C,failed\ncapacity_done:\nNOP`,{pages});free(f);
});
test('failed parser growth preserves the previously published frames and Bison state',()=>{
 const f=fixture(`${unit}\n${context}\n${set('BF_NAMESPACE+4',0)}\nLD BC,130\ntry_push:\nPUSH BC\nLD HL,400\nCALL compile32_push\nPOP BC\nJR C,push_failed\nDEC BC\nLD A,B\nOR C\nJR NZ,try_push\nLD A,99\npush_failed:\nOUT (0xF0),A\nLD HL,(CC32_STATE)\nLD (0xE820),HL\nlive:\nNOP\n${doneContext}`);live(f);assert.deepEqual(f.machine.stdout,[7]);assert.equal(word(f.memory,0xE820),400);assert.equal(parserFrames(f).count,16);free(f);
});
test('two compiler contexts preserve their page state and parser stacks when selected alternately',()=>{
 const f=fixture(`${unit}\n${context}\n${set('CC32_SEM',0x12345678)}\nLD HL,300\nCALL compile32_push\nJP C,failed\n${load('0xE800')}\nCALL compile32_new\nJP C,failed\n${save('0xE808')}\nLD HL,(CC32_STATE)\nLD (0xE820),HL\n${load('0xE808')}\nCALL compile32_view\nJP C,failed\nLD HL,401\nCALL compile32_push\nJP C,failed\n${load('0xE804')}\nCALL compile32_view\nJP C,failed\nLD HL,(CC32_STATE)\nLD (0xE822),HL\nLD HL,12\nCALL exec32_map\n${load('0xE808')}\nCALL compile32_delete\nJP C,failed\nlive:\nNOP\n${doneContext}`);live(f);assert.equal(word(f.memory,0xE820),300);assert.equal(word(f.memory,0xE822),300);assert.equal(u32(record(f,'U32_NAMESPACE',storedId(f,0xE800))),1);free(f);
});
