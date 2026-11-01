import test from 'node:test';
import assert from 'node:assert/strict';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
import {readU32} from '../../tools/shared/bank-inspect.mjs';
import {lookupDirectory} from '../../tools/shared/bank-directory.mjs';
test('IO state clears a recycled buffer including unread bytes and EOF flags',()=>{
 const f=kernelFixture(`LD HL,64
CALL mm_init
CALL mm_small_init
CALL buf_init
CALL vec_init
CALL sv32_init
; Warm the SV directory so publishing IO does not consume the recycled
; 1024-byte data slot for a new radix-directory node.
CALL sv32_new
JP C,failed
CALL sv32_new
JP C,failed
LD HL,640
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
LD HL,640
LD (BF_COUNT),HL
LD A,165
LD (BF_FILL),A
CALL buf_fill
JP C,failed
; Keep the size-class page alive while recycling the first slot.
LD HL,640
LD DE,0
CALL buf_new
JP C,failed
LD (0xEC04),HL
LD (0xEC06),DE
LD HL,(0xEC00)
LD DE,(0xEC02)
CALL buf_length
LD HL,(BF_CACHE+12)
LD (0xEC10),HL
LD HL,(BF_CACHE+14)
LD (0xEC12),HL
LD HL,(0xEC00)
LD DE,(0xEC02)
CALL buf_release
JP C,failed
CALL io46_new
JP C,failed
LD (0xEC08),HL
LD (0xEC0A),DE
XOR A
OUT (0xF2),A
HALT
failed:
OUT (0xF2),A
HALT`,{pages:64});
 f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);
 const pointer=b=>({page:b[0]+256*b[1],offset:b[2]+256*b[3]});
 const record=(space,id)=>{const p=lookupDirectory((...args)=>f.memory.peekPhysical(...args),pointer(f.memory.peekCpu(f.symbols[space+'_NAMESPACE'],4)),id);return f.memory.peekPhysical(p.page,p.offset,32);};
 const io=record('V32',readU32(f.memory.peekCpu(0xEC08,4))),b=record('BF',readU32(io,8));
 assert.deepEqual(b.slice(12,16),f.memory.peekCpu(0xEC10,4),'dirty slot was reused');
 assert(b[20]&1);const at=pointer(b.slice(12,16));
 assert.deepEqual(f.memory.peekPhysical(at.page,at.offset,640),new Uint8Array(640));
});
