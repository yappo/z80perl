import test from 'node:test';
import assert from 'node:assert/strict';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
import {word} from '../bank-b4/fixture.mjs';

// Exercise the actual resident helpers: nonzero high ID bytes, different
// record widths, an unrelated mapped window and lookup after deletion.
for(const [window,size] of [[5,16],[9,64],[10,32],[11,1024]])test(`fixed record window ${window} preserves full identities, width and stale-ID errors`,()=>{
 const f=kernelFixture(`LD HL,128
CALL mm_init
CALL mm_small_init
LD IX,0xE800
LD HL,${size}
CALL record_init
JP C,failed
LD HL,65535
LD (0xE804),HL
LD HL,0x1234
LD (0xE806),HL
CALL record_new
JP C,failed
LD (0xEC00),HL
LD (0xEC02),DE
LD IY,0x7ABC
CALL record_view${window}
JP C,failed
LD (0xEC04),HL
LD (0xEC06),BC
LD (HL),0xA5
LD HL,(0xEC00)
LD DE,(0xEC02)
LD A,${window}
CALL record_view
JP C,failed
LD (0xEC08),HL
LD A,(HL)
LD (0xEC0A),A
LD (0xEC0C),IY
LD (0xEC0E),IX
LD HL,(0xEC00)
LD DE,(0xEC02)
CALL record_delete
JP C,failed
LD HL,(0xEC00)
LD DE,(0xEC02)
CALL record_view${window}
JP NC,failed
LD (0xEC10),A
XOR A
failed:
OUT (0xF2),A`,{pages:128});
 f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);
 assert.deepEqual([...f.memory.peekCpu(0xEC00,4)],[255,255,52,18]);
 assert.equal(word(f.memory,0xEC04)>>>12,window);
 assert.equal(word(f.memory,0xEC04),word(f.memory,0xEC08));
 assert.equal(word(f.memory,0xEC06),size);assert.equal(f.memory.read(0xEC0A),0xA5);
 assert.equal(word(f.memory,0xEC0C),0x7ABC);assert.equal(word(f.memory,0xEC0E),0xE800);
 assert.equal(f.memory.read(0xEC10),5);assert.equal(word(f.memory,0xE808),0);
 for(const w of [6,7,8,12,13])assert.equal(f.memory.mapping[w],w);
});

test('nonzero SV entry still rejects a live identity with a zero owner count',()=>{
 const f=kernelFixture(`LD HL,128
CALL mm_init
CALL mm_small_init
CALL buf_init
CALL sv32_init
CALL sv32_new
JP C,failed
LD (0xEC00),HL
LD (0xEC02),DE
CALL sv32_view
JP C,failed
LD DE,4
ADD HL,DE
LD (HL),0
LD HL,(0xEC00)
LD DE,(0xEC02)
CALL sv32_retain
JP NC,failed
LD (0xEC04),A
LD HL,(0xEC00)
LD DE,(0xEC02)
CALL sv32_release
JP NC,failed
LD (0xEC05),A
LD HL,(0xEC00)
LD DE,(0xEC02)
CALL sv32_raw_view
JP C,failed
LD DE,4
ADD HL,DE
LD (HL),1
LD HL,(0xEC00)
LD DE,(0xEC02)
CALL sv32_release
JP C,failed
XOR A
failed:
OUT (0xF2),A`,{pages:128});
 f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);
 assert.deepEqual([...f.memory.peekCpu(0xEC04,2)],[2,2]);
 assert.equal(word(f.memory,f.symbols.V32_NAMESPACE+8),0);
});
