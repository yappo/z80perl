import test from 'node:test';
import assert from 'node:assert/strict';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
import {load,save,set,init,finish} from '../bank-runtime/fixture.mjs';
import {word} from '../bank-b4/fixture.mjs';
for(const start of [1,254,65534,0x8001fffe])test(`record allocation leaf handles collision, pruning and full IDs from ${start}`,()=>{
 const make=(ns,start,at)=>`LD IX,${ns}\nLD HL,32\nCALL record_init\nJP C,failed\n${set(ns+'+4',start)}\nCALL record_new\nJP C,failed\n${save(at)}\nCALL record_new\nJP C,failed\n${save(at+4)}`;
 const drop=(ns,at)=>`LD IX,${ns}\n${load(at)}\nCALL record_delete\nJP C,failed`;
 const f=kernelFixture(`${init}\n${make('0xE800',start,0xE900)}\n${make('0xEA20',start,0xE908)}
LD IX,0xE800\nCALL record_new\nJP C,failed\n${save('0xE910')}
${drop('0xE800',0xE910)}\nLD IX,0xE800\nCALL record_new\nJP C,failed\n${save('0xE914')}
${set('0xE804',start)}\nCALL record_new\nOUT (0xF0),A
${drop('0xEA20',0xE908)}\n${drop('0xEA20',0xE90C)}\n${drop('0xE800',0xE900)}\n${drop('0xE800',0xE904)}\n${drop('0xE800',0xE914)}\n${finish}`,{pages:128,maxTstates:100_000_000});
 f.machine.run();assert.equal(f.machine.exitCode,0);assert.deepEqual(f.machine.stdout,[6]);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);assert.equal(f.memory.mapping[5],5);
});
