import test, { after } from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import { assembleFile, assembleSource, symbolsOf, runMachine } from '../../build/m1/tools.mjs';

const demo = assembleFile('examples/m1/hello.asm');
const abi = symbolsOf(demo);
const observations = [];
const word = (m, a) => m[a] | (m[a + 1] << 8);
const ranges = [[abi.VALUE_BASE, abi.VALUE_END], [abi.VALUE_SP, abi.STATE_END],
  [abi.CPU_STACK_MIN, 65536]];

// These records are explicitly hand-built fixtures, never compiled Perl sources.
function fixture({ ops = [{ kind: 1, next: 2, operand: 1 }, { kind: 2, operand: 1 }],
  svs = [{ text: 'abc' }], entry = 1, opCount = ops.length, svCount = svs.length,
  version = 1, suffix = '' } = {}) {
  let source = `INCLUDE "runtime/m1.asm"\nORG 0x00C0\nDW 0x505A,${version},${entry},${opCount},${svCount}\nORG 0x6800\n`;
  for (const [i, sv] of svs.entries()) {
    const bytes = Buffer.from(sv.text ?? '', 'ascii');
    source += `string_${i}:\n` + (bytes.length ? `DB ${[...bytes].join(',')}\n` : '');
  }
  source += 'ORG 0xA800\n';
  for (const [i, sv] of svs.entries()) {
    source += `DB ${sv.tag ?? 2},${sv.bank ?? 0}\nDW ${sv.address ?? `string_${i}`},${sv.length ?? (sv.text ?? '').length},0\n`;
  }
  source += 'ORG 0x7800\n';
  for (const op of ops) source += `DB ${op.kind},0\nDW ${op.handler ?? (op.kind === 1 ? 'pp_const' : 'pp_print')},${op.next ?? 0},${op.child ?? 0},${op.sibling ?? 0},${op.operand ?? 0},1,0\n`;
  return assembleSource(source + suffix);
}

function execute(name, image, expected, options = {}) {
  const r = runMachine(image, { memoryFill: 0xa5, writableRanges: ranges, ...options });
  observations.push({ name, termination: r.termination, exitCode: r.exitCode,
    stdout: r.stdout.toString('ascii'), stderr: r.stderr.toString('ascii'), fault: r.fault,
    tstates: r.state.tstates, traceCount: r.traceCount, trace: r.trace.map(t => t.id),
    valueStackBytes: word(r.memory, abi.VALUE_SP) - abi.VALUE_BASE,
    valueStackHighWaterBytes: word(r.memory, abi.VALUE_HIGH_WATER) - abi.VALUE_BASE });
  assert.equal(r.fault, null);
  assert.equal(r.termination, expected.code ? 'abnormal' : 'normal');
  assert.equal(r.exitCode, expected.code ?? 0);
  assert.equal(r.stdout.toString('ascii'), expected.stdout ?? '');
  assert.equal(r.stderr.toString('ascii'), expected.code ? 'M1 runtime error\n' : '');
  if (!expected.code) assert.equal(word(r.memory, abi.VALUE_SP), abi.VALUE_BASE);
  // The runtime may write only its value stack, state, and CPU call stack.
  assert.equal(r.memory[abi.VALUE_END], 0xa5);
  assert.equal(r.memory[abi.VALUE_BASE - 1], 0xa5);
  return r;
}

test('assembler and pin bus preserve repeated I/O writes exactly once', () => {
  const image = assembleSource('ORG 0\nLD A,65\nOUT (0xF0),A\nOUT (0xF0),A\nLD (0x9000),A\nLD A,(0x9000)\nOUT (0xF1),A\nXOR A\nOUT (0xF2),A\nHALT');
  assert.deepEqual([...image.binary.slice(0, 6)], [0x3e, 65, 0xd3, 0xf0, 0xd3, 0xf0]);
  const r = runMachine(image);
  assert.equal(r.termination, 'normal');
  assert.equal(r.stdout.toString(), 'AA');
  assert.equal(r.stderr.toString(), 'A');
  assert.equal(r.memory[0x9000], 65);
  assert.equal(r.writes.get(0x9000), 1);
  assert.equal(r.io[0].address, 0x41f0);
});

test('HALT without exit notification is not normal completion', () => {
  assert.equal(runMachine(assembleSource('ORG 0\nHALT')).termination, 'halt-without-exit');
});
test('host timeout is distinct from normal exit, even after an exit byte', () => {
  for (const source of ['ORG 0\nJP 0', 'ORG 0\nXOR A\nOUT (0xF2),A\nloop: JP loop']) {
    const r = runMachine(assembleSource(source), { maxTstates: 200 });
    assert.equal(r.termination, 'timeout');
    assert.equal(r.state.tstates, 200);
  }
});

test('hand-built CONST/PRINT demo runs on Z80 and balances both stacks', () => {
  const r = execute('hello', demo, { stdout: 'Hello from Z80 Perl!\n' });
  assert.deepEqual(r.trace.map(t => t.id), [1, 2, 3, 4]);
  assert.equal(word(r.memory, abi.VALUE_HIGH_WATER), abi.VALUE_BASE + 6);
  assert.equal(r.state.registers.sp, abi.CPU_STACK_TOP);
  assert.deepEqual(r.phases.map(p => p.phase), [1, 2, 3]);
});
test('handler-returned next IDs determine execution, not array or tree order', () => {
  const image = fixture({ svs: [{ text: 'A' }, { text: 'B' }], ops: [
    { kind: 1, next: 3, sibling: 3, operand: 1 },
    { kind: 2, child: 1, operand: 2 },
    { kind: 1, next: 2, operand: 2 }
  ] });
  const r = execute('nonlinear-next', image, { stdout: 'AB' });
  assert.deepEqual(r.trace.map(t => t.id), [1, 3, 2]);
});
test('two print statements consume their own arguments without residual values', () => {
  execute('two-statements', fixture({ svs: [{ text: 'A' }, { text: 'B' }], ops: [
    { kind: 1, next: 2, operand: 1 }, { kind: 2, next: 3, operand: 1 },
    { kind: 1, next: 4, operand: 2 }, { kind: 2, operand: 1 }
  ] }), { stdout: 'AB' });
});
test('empty run terminates with no output', () => {
  execute('empty', fixture({ ops: [], svs: [], entry: 0 }), {});
});
test('empty string and undef produce no bytes', () => {
  execute('empty-string', fixture({ svs: [{ text: '' }] }), {});
  execute('undef', fixture({ svs: [{ tag: 0 }] }), {});
});
test('printing does not change the SV or its constant bytes', () => {
  const image = fixture();
  const r = execute('constant-preserved', image, { stdout: 'abc' });
  assert.deepEqual(r.memory.slice(abi.SV_BASE, abi.SV_BASE + 8), image.binary.slice(abi.SV_BASE, abi.SV_BASE + 8));
  assert.deepEqual(r.memory.slice(abi.CONST_BASE, abi.CONST_BASE + 3), new Uint8Array([97, 98, 99]));
});
test('PRINT detects stack underflow before output', () => {
  execute('underflow', fixture({ ops: [{ kind: 2, operand: 1 }] }), { code: 1 });
});
test('overflow stops at exactly the value stack boundary without overwriting the guard', () => {
  const r = execute('overflow', fixture({ ops: [{ kind: 1, next: 1, operand: 1 }] }),
    { code: 2 }, { maxTstates: 2_000_000, traceLimit: 8 });
  assert.equal(word(r.memory, abi.VALUE_SP), abi.VALUE_END);
  assert.equal(word(r.memory, abi.VALUE_HIGH_WATER), abi.VALUE_END);
  assert.equal(word(r.memory, abi.VALUE_END - 2), 1);
  assert.equal(r.traceCount, abi.VALUE_CAPACITY + 1);
  assert.equal(r.traceTruncated, true);
});
test('dangling values at end of run are an internal error', () => {
  execute('unbalanced', fixture({ ops: [{ kind: 1, operand: 1 }] }), { code: 9 });
});
test('invalid OP IDs, kinds, and handler addresses are rejected', () => {
  execute('bad-entry', fixture({ entry: 3 }), { code: 3 });
  execute('bad-next', fixture({ ops: [{ kind: 1, next: 2, operand: 1 }] }), { code: 3 });
  execute('bad-kind', fixture({ ops: [{ kind: 99 }] }), { code: 3 });
  execute('bad-handler', fixture({ ops: [{ kind: 1, operand: 1, handler: 'pp_print' }] }), { code: 3 });
});
test('invalid SV IDs are rejected', () => {
  for (const id of [0, 2, 65535]) execute(`bad-sv-${id}`,
    fixture({ ops: [{ kind: 1, operand: id }] }), { code: 4 });
});
test('PRINT rejects zero and overflowing argument counts', () => {
  for (const count of [0, 1025, 65535]) execute(`bad-argc-${count}`,
    fixture({ ops: [{ kind: 2, operand: count }] }), { code: 10 });
});
test('unsupported type and nonresident bank are not silently reinterpreted', () => {
  execute('integer-not-yet-supported', fixture({ svs: [{ tag: 1 }] }), { code: 5 });
  execute('unknown-type', fixture({ svs: [{ tag: 99 }] }), { code: 5 });
  execute('nonresident-bank', fixture({ svs: [{ text: 'abc', bank: 1 }] }), { code: 6 });
});
test('string reads validate both bounds and addition wraparound', () => {
  for (const [address, length] of [[0x67ff, 1], [0x7800, 1], [0x77ff, 2], [0x7000, 0xffff]]) {
    execute(`bad-string-${address}-${length}`, fixture({ svs: [{ address, length }] }), { code: 7 });
  }
  execute('last-byte', fixture({ svs: [{ address: 0x77ff, length: 1 }] }), { stdout: 'Z' },
    { prepareMemory(m) { m[0x77ff] = 90; } });
  execute('empty-at-end', fixture({ svs: [{ address: 0x7800, length: 0 }] }), {});
});
test('invalid image version and arena counts fail during boot', () => {
  for (const opts of [{ version: 2 }, { opCount: 513 }, { svCount: 257 }]) {
    const r = execute(`bad-image-${JSON.stringify(opts)}`, fixture(opts), { code: 11 });
    assert.equal(r.traceCount, 0);
  }
});
test('CPU stack low-water check precedes helper CALL and PUSH', () => {
  const image = fixture({ suffix: '\nORG 0x4000\nENTRY probe\nprobe: DI\nLD SP,0xF002\nLD HL,1\nJP runops\n' });
  const r = execute('cpu-stack-boundary', image, { code: 8 });
  assert.equal(r.memory[abi.CPU_STACK_MIN - 1], 0xa5);
});

after(() => {
  fs.mkdirSync('build/m1', { recursive: true });
  fs.writeFileSync('build/m1/runtime-observations.json', JSON.stringify({
    note: 'Observed Z80 runs; node:test assertions determine pass/fail.', observations
  }, null, 2) + '\n');
});
