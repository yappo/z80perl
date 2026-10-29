import test from 'node:test';
import assert from 'node:assert/strict';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
import {word} from '../bank-b4/fixture.mjs';

// Construct the owned vector directly to exercise a 4 KiB entry boundary
// without spending quadratic time inserting 513 keys through hv32_set.
test('M49 hash scan crosses entry 511/512 and releases every key',()=>{
 const f=kernelFixture(`LD HL,128
CALL mm_init
CALL mm_small_init
CALL buf_init
CALL vec_init
CALL sv32_init
CALL hv32_new
JP C,failed
LD (0xE800),HL
LD (0xE802),DE
CALL hv32_load
JP C,failed
LD HL,(H32_VECTOR)
LD DE,(H32_VECTOR+2)
LD (0xE808),HL
LD (0xE80A),DE
PUSH DE
PUSH HL
LD HL,513
LD (VC_COUNT),HL
LD HL,0
LD (VC_COUNT+2),HL
LD (0xE810),HL
POP HL
POP DE
CALL vec_resize
JP C,failed
insert:
CALL make_key
JP C,failed
LD HL,(0xE804)
LD DE,(0xE806)
LD (VC_ITEM),HL
LD (VC_ITEM+2),DE
LD HL,0
LD (VC_ITEM+4),HL
LD (VC_ITEM+6),HL
LD (VC_INDEX+2),HL
LD HL,(0xE810)
LD (VC_INDEX),HL
LD HL,(0xE808)
LD DE,(0xE80A)
CALL vec_write
JP C,failed
LD HL,(0xE810)
INC HL
LD (0xE810),HL
LD DE,513
OR A
SBC HL,DE
JP NZ,insert
LD HL,511
LD (0xE810),HL
query:
CALL make_key
JP C,failed
LD HL,(0xE804)
LD DE,(0xE806)
LD (H32_KEY),HL
LD (H32_KEY+2),DE
LD HL,(0xE800)
LD DE,(0xE802)
CALL hv32_exists
JP C,failed
OUT (0xF0),A
LD HL,(0xE804)
LD DE,(0xE806)
CALL buf_release
JP C,failed
LD HL,(0xE810)
INC HL
LD (0xE810),HL
LD DE,514
OR A
SBC HL,DE
JP NZ,query
LD HL,(0xE800)
LD DE,(0xE802)
CALL sv32_release
JP C,failed
XOR A
OUT (0xF2),A
HALT
failed:
OUT (0xF2),A
HALT
make_key:
LD HL,2
LD DE,0
CALL buf_new
RET C
LD (0xE804),HL
LD (0xE806),DE
PUSH DE
PUSH HL
LD HL,0
LD (BF_POS),HL
LD (BF_POS+2),HL
POP HL
POP DE
CALL buf_page
RET C
CALL byte32_map
LD HL,0xD000
ADD HL,DE
LD DE,(0xE810)
LD (HL),E
INC HL
LD (HL),D
XOR A
RET`,{pages:128,maxTstates:100000000});
 f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);
 assert.deepEqual(f.machine.stdout,[1,1,0]);
 assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);
 for(const n of ['V32_NAMESPACE','VC_NAMESPACE','BF_NAMESPACE'])assert.equal(word(f.memory,f.symbols[n]+8),0,n);
});
