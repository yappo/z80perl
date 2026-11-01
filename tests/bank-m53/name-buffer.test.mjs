import test from 'node:test';
import assert from 'node:assert/strict';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
test('name byte cache crosses pages, checks length and rejects a released ID',()=>{
 const f=kernelFixture(`LD HL,64
CALL mm_init
CALL mm_small_init
CALL buf_init
LD HL,4097
LD DE,0
CALL buf_new
JP C,failed
LD (0xEC00),HL
LD (0xEC02),DE
LD (BF_DST_ID),HL
LD (BF_DST_ID+2),DE
LD HL,0
LD (BF_DST_POS),HL
LD (BF_DST_POS+2),HL
LD (BF_COUNT+2),HL
LD HL,4097
LD (BF_COUNT),HL
LD A,65
LD (BF_FILL),A
CALL buf_fill
JP C,failed
LD HL,0xEC00
LD DE,G32_RANGE
LD BC,4
LDIR
LD HL,4094
LD (G32_RANGE+4),HL
LD HL,0
LD (G32_RANGE+6),HL
LD B,3
read:
PUSH BC
CALL glob32_read_byte
JP C,failed
OUT (0xF0),A
POP BC
DJNZ read
CALL glob32_read_byte
LD (0xEC10),A
LD HL,0
LD (G32_RANGE+4),HL
LD (G32_RANGE+6),HL
CALL glob32_read_byte
JP C,failed
LD HL,(0xEC00)
LD DE,(0xEC02)
CALL buf_release
JP C,failed
CALL glob32_read_byte
LD (0xEC11),A
XOR A
OUT (0xF2),A
HALT
failed:
OUT (0xF2),A
HALT`,{pages:64});
 f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.deepEqual(f.machine.stdout,[65,65,65]);
 assert.equal(f.memory.read(0xEC10),f.symbols.MM_E_RANGE);assert.equal(f.memory.read(0xEC11),f.symbols.MM_E_ABSENT);
});
