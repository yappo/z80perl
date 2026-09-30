import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
import {createBankMachine} from '../../tools/bank/run.mjs';
import {measureCapacity} from '../../tools/bank/capacity.mjs';
import {instrumentMachine} from '../../tools/bank/measurement.mjs';
const image=JSON.parse(fs.readFileSync('build/bank/runtime/image.json'));

test('physical accounting reconciles all allocated pages and instrumentation preserves execution',()=>{
 const source='my $s="abc";my @a=(1,2);print $s;';
 const plain=createBankMachine(image,source,{traceLimit:0,maxTstates:100000000}).run();
 const phases=[];const m=createBankMachine(image,source,{traceLimit:0,maxTstates:100000000,observePhase:e=>phases.push({phase:e.phase,capacity:measureCapacity(m.memory,image.kernel.symbols)})});
 const probe=instrumentMachine(m,image);m.run();
 assert.equal(m.fault,null);assert.deepEqual(m.result(),plain.result());
 assert.deepEqual(m.memory.snapshot(),plain.memory.snapshot());
 assert.deepEqual(phases.map(p=>p.phase),[0,1,2,3,4]);
 for(const {capacity:c} of phases){const p=c.physical;
  assert.equal(c.dynamicBytes,p.wholePages*4096+p.headers+p.tail+p.freeSlotBytes+p.usedSlotBytes);
  assert.equal(c.dynamicPages,c.ramPages-17-c.freePages);
 }
 assert.ok(probe.sample().bufferCopyBytes>0);assert.ok(probe.sample().bufferFillBytes>0);
 assert.ok(probe.sample().peakDynamicRamBytes>=Math.max(...phases.map(p=>p.capacity.dynamicBytes)));
 const s=image.kernel.symbols;m.memory.load(14,s.MM_FREE_COUNT&4095,Uint8Array.of(0,0));
 assert.throws(()=>measureCapacity(m.memory,s),/bitmap\/count/);
});

test('completed buffer transfers count each byte once across forward, backward and page boundaries',()=>{
 const f=kernelFixture(`LD HL,128
CALL mm_init
CALL mm_small_init
CALL buf_init
LD HL,8194
LD DE,0
CALL buf_new
JP C,failed
LD (BF_DST_ID),HL
LD (BF_DST_ID+2),DE
LD (BF_SRC_ID),HL
LD (BF_SRC_ID+2),DE
LD HL,0
LD (BF_DST_POS),HL
LD (BF_DST_POS+2),HL
LD (BF_SRC_POS),HL
LD (BF_SRC_POS+2),HL
LD (BF_COUNT+2),HL
LD HL,8194
LD (BF_COUNT),HL
LD A,65
LD (BF_FILL),A
CALL buf_fill
JP C,failed
LD HL,1
LD (BF_DST_POS),HL
LD HL,8193
LD (BF_COUNT),HL
CALL buf_copy
JP C,failed
LD HL,0
LD (BF_DST_POS),HL
LD HL,1
LD (BF_SRC_POS),HL
CALL buf_copy
JP C,failed
XOR A
OUT (0xF2),A
HALT
failed:
OUT (0xF2),A`,{pages:128});
 const p=instrumentMachine(f.machine,f.image);f.machine.run();
 assert.equal(f.machine.exitCode,0,f.machine.fault);
 assert.equal(p.counts.bufferFillBytes,8194);assert.equal(p.counts.bufferCopyBytes,16386);
});
