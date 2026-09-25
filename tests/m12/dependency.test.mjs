import test from 'node:test';
import assert from 'node:assert/strict';
import { assembleFile, assembleSource, runMachine, runSource } from '../../build/m12/tools.mjs';

test('the current interpreter reset vector runs the same compiler as its ENTRY address', () => {
  const image = assembleFile('runtime/m12.asm');
  assert.equal(image.origin, 0);
  assert.deepEqual([...image.binary.slice(0, 3)], [0xc3, image.entry & 255, image.entry >>> 8]);
  const source = 'my $n=0; while($n<3){print $n; $n++;} warn "done\\n";';
  const direct = runSource(source, { image });
  const reset = runSource(source, { image: { ...image, entry: 0 } });
  for (const result of [direct, reset]) {
    assert.equal(result.fault, null);
    assert.equal(result.termination, 'normal');
    assert.equal(result.exitCode, 0);
    assert.equal(result.stdout.toString(), '012');
    assert.equal(result.stderr.toString(), 'done\n');
  }
  // The reset path adds exactly one JP nn (10 T-states).
  assert.equal(reset.state.tstates - direct.state.tstates, 10);
});

test('the assembler adapter and pin bus can load and execute above 0x7fff', () => {
  const image = assembleSource('ORG 0x8000\nLD A,42\nOUT (0xf0),A\nXOR A\nOUT (0xf2),A\nHALT');
  assert.equal(image.origin, 0x8000);
  const result = runMachine(image);
  assert.equal(result.fault, null);
  assert.equal(result.termination, 'normal');
  assert.equal(result.exitCode, 0);
  assert.equal(result.stdout.toString(), '*');
  assert.equal(result.stderr.length, 0);
  assert.ok(result.state.registers.pc >= 0x8000);
});
