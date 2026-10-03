import test from 'node:test';
import assert from 'node:assert/strict';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
for(const fill of [0xa5,0xff])test(`context initialization clears all 4096 bytes previously containing ${fill}`,()=>{
 const f=kernelFixture(`LD HL,0xC000
LD DE,0xC001
LD BC,4095
LD (HL),${fill}
LDIR
LD A,0x93
LD (0xBFFF),A
LD (0xD000),A
LD IX,0x1234
LD IY,0x5678
CALL context32_clear_page
LD (0xE900),IX
LD (0xE902),IY
XOR A
OUT (0xF2),A
HALT`,{pages:32});
 const maps=[...f.memory.mapping];f.machine.run();
 assert.equal(f.machine.exitCode,0,f.machine.fault);
 assert.deepEqual(f.memory.peekCpu(0xc000,4096),new Uint8Array(4096));
 assert.equal(f.memory.read(0xbfff),0x93);assert.equal(f.memory.read(0xd000),0x93);
 assert.deepEqual([...f.memory.peekCpu(0xe900,4)],[0x34,0x12,0x78,0x56]);
 assert.deepEqual(f.memory.mapping,maps);assert.ok(f.machine.minSp>=0xff00);
});
