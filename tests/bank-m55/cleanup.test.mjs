import test from 'node:test';
import assert from 'node:assert/strict';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
import {word} from '../bank-b4/fixture.mjs';
for(const owned of [false,true])for(const mode of [0,2])test(`optional cleanup preserves release semantics (owned=${owned}, mode=${mode})`,()=>{
 const f=kernelFixture(`LD HL,32
CALL mm_init
CALL mm_small_init
CALL buf_init
CALL vec_init
CALL sv32_init
LD HL,12
CALL exec32_map
${owned?`LD HL,7
LD DE,0
CALL buf_new
JP C,failed
LD (AZ42_SAVED),HL
LD (AZ42_SAVED+2),DE
CALL sv32_new
JP C,failed
LD (WN42_TARGET),HL
LD (WN42_TARGET+2),DE`:''}
LD A,${mode}
LD (WN42_MODE),A
CALL run32_cleanup
JP C,failed
XOR A
OUT (0xF2),A
HALT
failed:
OUT (0xF2),A
HALT`,{pages:32});
 f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);
 for(const name of ['AZ42_SAVED','WN42_TARGET'])assert.deepEqual([...f.memory.peekCpu(f.symbols[name],4)],[0,0,0,0]);
 assert.equal(f.memory.read(f.symbols.WN42_MODE),0);
 assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),15);
});
