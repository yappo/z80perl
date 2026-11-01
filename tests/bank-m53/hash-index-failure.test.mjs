import test from 'node:test';
import assert from 'node:assert/strict';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
import {readU32} from '../../tools/shared/bank-inspect.mjs';

test('optional hash index allocation failure falls back and can retry without leaking',()=>{
 const f=kernelFixture(`LD HL,32
CALL mm_init
CALL mm_small_init
CALL buf_init
CALL vec_init
CALL sv32_init
CALL hv32_new
JP C,failed
LD (0xEC00),HL
LD (0xEC02),DE
LD A,1
LD (0xEC08),A
insert:
LD HL,1
LD DE,0
CALL buf_new
JP C,failed
LD (0xEC04),HL
LD (0xEC06),DE
LD (BF_DST_ID),HL
LD (BF_DST_ID+2),DE
LD HL,0
LD (BF_DST_POS),HL
LD (BF_DST_POS+2),HL
LD (BF_COUNT+2),HL
LD HL,1
LD (BF_COUNT),HL
LD A,(0xEC08)
LD (BF_FILL),A
CALL buf_fill
JP C,failed
LD HL,0xEC04
LD DE,H32_KEY
LD BC,4
LDIR
LD HL,0
LD (H32_VALUE),HL
LD (H32_VALUE+2),HL
LD HL,(0xEC00)
LD DE,(0xEC02)
CALL hv32_set
JP C,failed
LD HL,(0xEC04)
LD DE,(0xEC06)
CALL buf_release
JP C,failed
LD A,(0xEC08)
INC A
LD (0xEC08),A
CP 9
JP NZ,insert
; Eight entries exist, but their first index has not yet been built.
; Refuse a new BUF ID, leaving the existing key/entry storage readable.
LD HL,BF_NAMESPACE+4
LD DE,0xEC10
LD BC,4
LDIR
LD HL,0
LD (BF_NAMESPACE+4),HL
LD (BF_NAMESPACE+6),HL
LD HL,(0xEC00)
LD DE,(0xEC02)
CALL hv32_exists
JP C,failed
OUT (0xF0),A
LD A,(HX_ACTIVE)
OUT (0xF0),A
LD HL,HX_NEW
LD DE,0xEC14
LD BC,4
LDIR
; Restore allocation and prove the same lookup builds its index normally.
LD HL,0xEC10
LD DE,BF_NAMESPACE+4
LD BC,4
LDIR
LD HL,(0xEC00)
LD DE,(0xEC02)
CALL hv32_exists
JP C,failed
OUT (0xF0),A
LD A,(HX_ACTIVE)
OUT (0xF0),A
LD HL,(0xEC00)
LD DE,(0xEC02)
CALL sv32_release
JP C,failed
XOR A
OUT (0xF2),A
HALT
failed:
OUT (0xF2),A
HALT`,{pages:32});
 f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);
 assert.deepEqual(f.machine.stdout,[1,0,1,1]);
 assert.equal(readU32(f.memory.peekCpu(0xEC14,4)),0);
 for(const name of ['BF_NAMESPACE','VC_NAMESPACE','V32_NAMESPACE'])assert.equal(readU32(f.memory.peekCpu(f.symbols[name]+8,4)),0,name);
 const free=f.memory.peekCpu(f.symbols.MM_FREE_COUNT,2);
 assert.equal(free[0]+256*free[1],32-17);
});
