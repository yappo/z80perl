import test from 'node:test';
import assert from 'node:assert/strict';
import {kernelFixture} from './kernel-fixture.mjs';

for (const [operation, instructions] of [
  ['final release', 'CALL buf_release'],
  ['direct directory removal', 'LD IX,BF_NAMESPACE\nCALL id_remove'],
  ['directory reinitialization', 'LD IX,BF_NAMESPACE\nCALL id_namespace_init'],
]) {
  test('looking up a previously read buffer after ' + operation, () => {
    const buffer = 'LD HL,(0xEA00)\nLD DE,(0xEA02)';
    const {machine, symbols} = kernelFixture(`LD HL,64
CALL mm_init
CALL mm_small_init
CALL buf_init
LD HL,25
LD DE,0
CALL buf_new
JP C,unexpected
LD (0xEA00),HL
LD (0xEA02),DE
CALL buf_length
JP C,unexpected
${buffer}
${instructions}
JP C,unexpected
${buffer}
CALL buf_length
JP NC,unexpected
OUT (0xF0),A
XOR A
OUT (0xF2),A
HALT
unexpected:
LD A,255
OUT (0xF2),A`);
    machine.run();
    assert.equal(machine.exitCode, 0);
    assert.deepEqual(machine.stdout, [symbols.MM_E_ABSENT]);
  });
}
