import test from 'node:test';
import assert from 'node:assert/strict';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
import {load,save,set,init,value,finish} from '../bank-runtime/fixture.mjs';
import {word} from '../bank-b4/fixture.mjs';
import {record,storedId,u32} from '../bank-b4/inspect.mjs';
for(const [name,next,error,values] of [
 ['first allocation',0,7,[3,1,2]],
 ['second allocation',0xffffffff,7,[3,1,2]],
 ['third allocation',0xfffffffe,7,[3,1,2]],
 ['invalid numeric value',100,9,[3,'x',2]],
])test('merge sort preserves owners on '+name,()=>{
 const body=`${init}\nCALL av32_new\nJP C,failed\n${save('0xE800')}\n${save('LP32_FRAME+28')}
${values.map((v,i)=>`${value(v)}\nJP C,failed\n${save('0xE810')}\n${save('A32_VALUE')}\n${set('A32_INDEX',i)}\n${load('0xE800')}\nCALL av32_set\nJP C,failed\n${load('0xE810')}\nCALL sv32_release\nJP C,failed`).join('\n')}
${load('0xE800')}\nCALL av32_load\nJP C,failed\nLD HL,A32_VECTOR\nLD DE,0xE820\nLD BC,4\nLDIR\n${set('VC_NAMESPACE+4',next)}\nLD A,1\nCALL merge32_sort\nLD (0xE824),A\nlive:\nNOP\n${load('0xE800')}\nCALL sv32_release\nJP C,failed\n${finish}`;
 const f=kernelFixture(body,{pages:128,maxTstates:100_000_000});
 f.machine.advance(100_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);
 assert.equal(f.machine.done,false);assert.equal(f.memory.read(0xE824),error);
 const av=record(f,'V32_NAMESPACE',storedId(f,0xE800));assert.equal(u32(av,8),storedId(f,0xE820));
 for(const s of ['MG32_A','MG32_B','MG32_RUNS'])assert.equal(storedId(f,f.symbols[s]),0);
 f.machine.run();assert.equal(f.machine.exitCode,0);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);
});
