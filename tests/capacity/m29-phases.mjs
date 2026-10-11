// Explicitly invoked by npm run test:capacity:m29; excluded from routine test globs.
import test from 'node:test';
import assert from 'node:assert/strict';
import {fixture,call,add,release} from '../bank-b5/fixture.mjs';
test('M29 queue spans multiple physical pages and releases all closures',()=>{
 const code='my $n;BEGIN{$n=0}'+Array.from({length:260},()=> 'END{$n++}').join('')+'print "R";';
 // Keep the original 260-block input. The first 2e9-T-state attempt timed out
 // during compilation. Record queue length in the assembly driver so this
 // capacity check can use ordinary execution rather than per-tick debugging.
 const body=add+`
CALL exec32_mapping
PUSH HL
CALL module32_map
LD HL,(PH32_QUEUE)
LD DE,(PH32_QUEUE+2)
CALL vec_length
JP C,failed
LD (0x4F00),HL
LD (0x4F02),DE
POP HL
CALL exec32_map
XOR A
`+call('phase32_finish');
 const f=fixture([code],body,{pages:256,maxTstates:4_000_000_000});release(f);
 assert.equal(f.memory.read(0x4F00)+256*f.memory.read(0x4F01),260);
 assert.equal(f.memory.read(0x4F02)+256*f.memory.read(0x4F03),0);
 assert.equal(Buffer.from(f.machine.stdout).toString(),'R');
 console.log('M29 capacity T-states:',f.machine.cpu.getState().tstates);
});
