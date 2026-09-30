import assert from 'node:assert/strict';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
import {ByteInput,encodeSources} from '../../build/bank/tools.mjs';
import {checkBankOwnership,readU32} from '../../tools/shared/bank-inspect.mjs';
import {finish,load,save,set} from '../bank-runtime/fixture.mjs';
export {load,save,set,readU32};
export const named=sources=>sources.map((source,i)=>typeof source==='string'?{name:`unit-${i+1}.pl`,bytes:new TextEncoder().encode(source)}:source);
export const call=name=>`CALL ${name}\nJP C,failed`;
export const add=`${call('machine32_enter')}\n${call('machine32_source')}\n${call('machine32_commit')}`;
export function fixture(sources,body,{pages=128,maxTstates=500_000_000,rawInput}={}){
 const inputs=named(sources),input=new ByteInput(rawInput??encodeSources(inputs));
 const f=kernelFixture(`LD HL,${pages}\n${call('machine32_initialize')}\n${body}\n${call('machine32_close')}\n${finish}`,{pages,maxTstates,input});
 f.sources=inputs;return f;
}
export function pause(f,label='LIVE'){
 f.machine.advance(f.machine.options.maxTstates,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols[label]);
 assert.equal(f.machine.done,false,JSON.stringify(f.machine.result()));return f;
}
export function owners(f){const v=checkBankOwnership(f.memory,f.symbols,{machineRoots:true});assert.deepEqual(v.problems,[]);return v;}
export const root=(f,name)=>readU32(f.memory.peekCpu(f.symbols[name],4));
export function release(f){
 f.machine.run();assert.equal(f.machine.fault,null);assert.equal(f.machine.exitCode,0,JSON.stringify(f.machine.result()));
 assert.equal(f.machine.termination,'normal');assert.equal(f.memory.mapping[12],12);assert.equal(f.memory.read(f.symbols.MM_FREE_COUNT)|(f.memory.read(f.symbols.MM_FREE_COUNT+1)<<8),f.memory.profile.ranges[0].count-17);
 const v=owners(f);for(const [name,records] of v.all)assert.equal(records.size,0,name);
 assert.equal(root(f,'M32_GLOBAL'),0);assert.equal(root(f,'M32_FRAMES'),0);
}
