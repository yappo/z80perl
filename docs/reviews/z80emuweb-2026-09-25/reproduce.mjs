// Audit probes only. This file does not patch z80emuweb or change its tests.
// Run from the z80-perl Git root: node docs/reviews/z80emuweb-2026-09-25/reproduce.mjs
import { build } from 'esbuild';
import { execFileSync } from 'node:child_process';
import { mkdir, writeFile, readFile } from 'node:fs/promises';
import { readFileSync } from 'node:fs';
import { fileURLToPath, pathToFileURL } from 'node:url';
import path from 'node:path';
import { isDeepStrictEqual } from 'node:util';

const root = fileURLToPath(new URL('../../../', import.meta.url));
const repo = path.join(root, 'z80emuweb');
const output = path.join(root, 'build/z80emuweb-audit-2026-09-25');
await mkdir(output, { recursive: true });
const names = ['core-z80', 'assembler-z80', 'machine-chipsets', 'machine-pcg815', 'firmware-monitor', 'firmware-z80-basic', 'lcd-144x32'];
const alias = Object.fromEntries(names.map(name => [`@z80emu/${name}`, path.join(repo, 'packages', name, 'src/index.ts')]));
const bundle = path.join(output, 'modules.mjs');
await build({
  stdin: { contents: names.map(name => `export * from '@z80emu/${name}';`).join('\n'), resolveDir: root },
  alias, bundle: true, platform: 'node', format: 'esm', outfile: bundle,
});
const { Z80Cpu, BasicChipset, PCG815Machine, assemble, BASIC_INTERPRETER_ROM_IMAGE } = await import(pathToFileURL(bundle));
const observations = [];
function record(id, input, expected, actual, classification) {
  const matchesExpected = isDeepStrictEqual(expected, actual);
  observations.push({ id, classification: classification ?? (matchesExpected ? 'control' : 'confirmed'), input, expected, actual, matchesExpected });
}
const hex = (value, width = 2) => value.toString(16).toUpperCase().padStart(width, '0');

// A flat 64 KiB bus, independent of PC-G815 ROM/firmware and of the assembler.
class Harness {
  cpu = new Z80Cpu({ strictUnsupportedOpcodes: true });
  memory = new Uint8Array(65536);
  pins = this.cpu.getPinsOut();
  prevWrite = false;
  ioWrites = [];
  constructor(bytes = [], registers = {}, state = {}) {
    this.memory.set(bytes);
    this.load({ ...this.cpu.getState(), ...state, registers: { ...this.cpu.getState().registers, ...registers } });
  }
  load(state) { this.cpu.loadState(state); this.pins = this.cpu.getPinsOut(); this.prevWrite = false; }
  step(signals = {}) {
    const data = this.pins.m1 && this.pins.iorq ? 0xFF :
      this.pins.mreq && this.pins.rd ? this.memory[this.pins.addr] : 0xFF;
    this.pins = this.cpu.tick({ data, wait: false, int: false, nmi: false, busrq: false, reset: false, ...signals });
    const writing = this.pins.wr && (this.pins.mreq || this.pins.iorq);
    if (writing && !this.prevWrite) {
      if (this.pins.mreq) this.memory[this.pins.addr] = this.pins.dataOut;
      else this.ioWrites.push({ port: this.pins.addr, value: this.pins.dataOut });
    }
    this.prevWrite = writing;
  }
  instruction() {
    const before = this.cpu.getState().tstates;
    do {
      this.step();
      if (this.cpu.getState().tstates - before > 1000) throw new Error('Instruction limit exceeded');
    } while (this.cpu.getState().queueDepth !== 0);
    return this.cpu.getState().tstates - before;
  }
  untilHalt() {
    for (let i = 0; i < 1000; i++) {
      this.step();
      if (this.cpu.getState().halted && this.cpu.getState().queueDepth === 0) return this.cpu.getState();
    }
    throw new Error('HALT not reached');
  }
}

// Known previously fixed cases are controls; they must continue to pass.
{
  const h = new Harness([0xDD, 0x6E, 2], { h: 0xAB, l: 0xCD, ix: 0x7800 });
  h.memory[0x7802] = 0x12;
  h.instruction();
  const r = h.cpu.getState().registers;
  record('CONTROL-indexed-L', 'DD 6E 02; HL=ABCD IX=7800 [7802]=12', { hl: 'AB12', ix: '7800' }, { hl: hex((r.h << 8) | r.l, 4), ix: hex(r.ix, 4) }, 'control');
  const io = new Harness([0xD3, 0xF0], { a: 0x41 });
  io.instruction();
  record('CONTROL-io-address', 'OUT (F0),A; A=41', [{ port: 0x41F0, value: 0x41 }], io.ioWrites, 'control');
}

for (const [name, opcode] of [['LDI', 0xA0], ['LDD', 0xA8], ['LDIR', 0xB0], ['LDDR', 0xB8]]) {
  const h = new Harness([0xED, opcode], { f: 0xC1, b: 0, c: 1, h: 0x20, d: 0x30 });
  h.memory[0x2000] = 0x42;
  h.instruction();
  record(`CPU-01-${name}`, `${name}; F=C1 BC=0001 HL=2000 DE=3000 [2000]=42`,
    { copied: 0x42, flagsSZC: 'C1' }, { copied: h.memory[0x3000], flagsSZC: hex(h.cpu.getState().registers.f & 0xC1) });
}
{
  const h = new Harness([0xED, 0x44], { a: 0x10 });
  h.instruction();
  const r = h.cpu.getState().registers;
  record('CPU-02-NEG', 'NEG; A=10', { a: 'F0', halfCarry: false }, { a: hex(r.a), halfCarry: Boolean(r.f & 0x10) });
}
for (const [name, bytes, expected, registers] of [
  ['NOP', [0x00], 4, {}], ['LD B,C', [0x41], 4, {}], ['LD A,n', [0x3E, 1], 7, {}],
  ['INC BC', [0x03], 6, {}], ['ADD HL,BC', [0x09], 11, {}], ['PUSH BC', [0xC5], 11, {}],
  ['JP nn', [0xC3, 0x10, 0], 10, {}], ['JR e', [0x18, 0], 12, {}],
  ['DJNZ taken', [0x10, 0], 13, { b: 2 }], ['DJNZ not taken', [0x10, 0], 8, { b: 1 }],
  ['LDI', [0xED, 0xA0], 16, { h: 0x20, d: 0x30, c: 1 }],
]) {
  record(`CPU-03-${name}`, { bytes: bytes.map(x => hex(x)).join(' '), registers, wait: false }, expected, new Harness(bytes, registers).instruction());
}

// Arithmetic oracle uses signed range checks, independently of the core's
// XOR-based overflow helpers. Only documented flag bits are compared (D7).
{
  const h = new Harness();
  const base = h.cpu.getState();
  const signed = x => x < 128 ? x : x - 256;
  for (const [name, opcode, subtract, useCarry, compare] of [
    ['ADD', 0x80, false, false, false], ['ADC', 0x88, false, true, false],
    ['SUB', 0x90, true, false, false], ['SBC', 0x98, true, true, false],
    ['CP', 0xB8, true, false, true],
  ]) {
    let cases = 0, mismatches = 0;
    const examples = [];
    h.memory[0] = opcode; // A with B
    for (let a = 0; a < 256; a++) for (let b = 0; b < 256; b++) for (let c = 0; c < (useCarry ? 2 : 1); c++) {
      h.load({ ...base, registers: { ...base.registers, a, b, f: c } });
      h.instruction();
      const full = subtract ? a - b - c : a + b + c;
      const value = full & 255;
      const signedFull = subtract ? signed(a) - signed(b) - c : signed(a) + signed(b) + c;
      const half = subtract ? (a % 16) - (b % 16) - c < 0 : (a % 16) + (b % 16) + c > 15;
      const f = (value & 128) | (value === 0 ? 64 : 0) | (half ? 16 : 0) |
        (signedFull < -128 || signedFull > 127 ? 4 : 0) | (subtract ? 2 : 0) | (full < 0 || full > 255 ? 1 : 0);
      const r = h.cpu.getState().registers;
      cases++;
      if (r.a !== (compare ? a : value) || (r.f & 0xD7) !== f) {
        mismatches++;
        if (examples.length < 3) examples.push({ a: hex(a), b: hex(b), carry: c, expectedA: hex(compare ? a : value), actualA: hex(r.a), expectedFlags: hex(f), actualFlags: hex(r.f & 0xD7) });
      }
    }
    record(`CPU-06-${name}-exhaustive`, { opcode: hex(opcode), cases, comparedFlags: 'S Z H P/V N C' }, 0, mismatches,
      mismatches ? 'confirmed' : 'control');
    observations.at(-1).examples = examples;
  }
}
{
  const h = new Harness([0xF3, 0xFB, 0x00, 0x76]);
  h.memory[0x38] = 0x76;
  h.step({ int: true }); // IFF1=false; deassert long before EI.
  const result = h.untilHalt();
  record('CPU-04-INT-pulse', 'DI; EI; NOP; HALT. INT active only for the first T-state while IFF1=false.',
    { pc: '0004', sp: 'FFFF' }, { pc: hex(result.registers.pc, 4), sp: hex(result.registers.sp, 4) });
  const cpu = new Z80Cpu();
  cpu.reset();
  record('CPU-04-reset-mode', 'Z80Cpu.reset()', 0, cpu.getState().im);
  const n = new Harness([], { sp: 0x8000 }, { iff1: true, iff2: true });
  n.step({ nmi: true });
  while (n.cpu.getState().queueDepth) n.step();
  n.step({ nmi: true }); // New edge after steps with nmi=false.
  while (n.cpu.getState().queueDepth) n.step();
  record('CPU-04-nested-NMI', 'IFF1=IFF2=true; accept two NMI edges without EI/DI in between',
    { iff1: false, iff2: true }, { iff1: n.cpu.getState().iff1, iff2: n.cpu.getState().iff2 });
}
{
  const h = new Harness([0x00]);
  h.step(); // first T-state of M1
  h.step({ busrq: true });
  record('CPU-05-BUSRQ', 'NOP first M1 T-state, then BUSRQ=true at second tick', false, h.pins.busak);
}
{
  const original = new Harness([0x3E, 0x04, 0x76]); // LD A,04; HALT
  original.step(); original.step(); original.step();
  const saved = original.cpu.getState();
  const clone = new Harness([0x3E, 0x04, 0x76]);
  clone.load(saved);
  const select = state => ({ a: state.registers.a, b: state.registers.b, pc: state.registers.pc });
  record('STATE-01-mid-instruction', { bytes: '3E 04 76', snapshotAtTick: 3, pc: saved.registers.pc, queueDepth: saved.queueDepth },
    select(original.untilHalt()), select(clone.untilHalt()));
  const a = new Harness([0xFB, 0x00, 0x76]);
  a.instruction(); // Snapshot even at an instruction boundary can lose EI delay.
  const b = new Harness([0xFB, 0x00, 0x76]);
  b.load(a.cpu.getState());
  a.memory[0x38] = b.memory[0x38] = 0x76;
  const pcAtFirstAck = h => {
    for (let i = 0; i < 100; i++) {
      h.step({ int: true });
      if (h.pins.m1 && h.pins.iorq) return h.cpu.getState().registers.pc;
    }
    throw new Error('ACK not reached');
  };
  record('STATE-01-EI-delay', 'Snapshot after EI (queueDepth=0); assert INT after restoring', pcAtFirstAck(a), pcAtFirstAck(b));
}
{
  const a = new PCG815Machine();
  a.out8(0x1B, 0); a.write8(0x4000, 0x11);
  a.out8(0x1B, 4); a.write8(0x4000, 0x22);
  a.out8(0x19, 0x21); // system ROM bank 2, banked ROM bank 1
  const b = new PCG815Machine();
  b.loadSnapshot(a.createSnapshot());
  b.out8(0x1B, 0); const bank0 = b.read8(0x4000);
  b.out8(0x1B, 4); const bank1 = b.read8(0x4000);
  record('STATE-02-banks', 'RAM bank0[4000]=11 bank1[4000]=22; port19=21; snapshot with bank1 active, restore to new machine',
    { bank0: 0x11, bank1: 0x22, exRomBank: 2 }, { bank0, bank1, exRomBank: b.getActiveExRomBank() });
}

function asm(source) {
  try {
    const r = assemble(source, { filename: 'audit.asm', addressRange: { start: 0, end: 0xFFFF } });
    return { ok: r.ok, bytes: Array.from(r.binary).map(x => hex(x)).join(' '), symbols: r.symbols, errors: r.diagnostics.map(d => d.message) };
  } catch (e) { return { exception: e.message }; }
}
for (const source of ['LD IXH,(IX+1)', 'LD (HL),IXH', 'LD H,IXL']) {
  const result = asm(source);
  record(`ASM-01-${source}`, source, false, result.ok);
  observations.at(-1).details = result;
}
{
  const source = 'ORG 0x100\nSTART: DB 1,2,3\nSIZE EQU $-START\nDW SIZE';
  const result = asm(source);
  record('ASM-02-EQU-current-address', source, '01 02 03 03 00', result.bytes);
  observations.at(-1).details = result;
}
for (const [directive, source] of [['ORG', 'BASE EQU 0x100\nORG BASE\nNOP'], ['DS', 'COUNT EQU 4\nDS COUNT\nNEXT: NOP']]) {
  const result = asm(source);
  record(`ASM-03-symbolic-layout-${directive}`, source, true, result.ok);
  observations.at(-1).details = result;
}
for (const source of ['ORG', 'DB 256', 'DS 1,256']) {
  const result = asm(source);
  record(`ASM-04-diagnostics-${source}`, source, 'diagnostics', 'exception' in result ? 'exception' : 'diagnostics');
  observations.at(-1).details = result;
}
{
  const source = 'EX AF,AF\x27 ; swap registers';
  const result = asm(source);
  record('ASM-05-shadow-comment', source, { ok: true, bytes: '08' }, { ok: result.ok, bytes: result.bytes });
  observations.at(-1).details = result;
}
{
  const source = 'DS 65537,0xAA';
  const r = assemble(source, { filename: 'audit.asm', addressRange: { start: 0, end: 0xFFFF } });
  record('ASM-06-image-overflow', source, false, r.ok);
  observations.at(-1).details = { binaryLength: r.binary.length, listingBytes: r.listing[0]?.bytes.length, errors: r.diagnostics };
}

// Generic chipset behaviour, not a claim that PC-G815 decodes upper I/O bits.
{
  const memory = new Uint8Array(65536);
  memory.set([0x3E, 0x41, 0xD3, 0xF0, 0x76]);
  const writes = [];
  const chip = new BasicChipset({
    memory: { read8: a => memory[a], write8: (a, v) => { memory[a] = v; } },
    io: { in8: () => 0xFF, out8: (port, value) => writes.push({ port, value }) },
  });
  chip.attachCpu(new Z80Cpu()); chip.tick(100);
  record('DESIGN-01-chipset-port-width', 'LD A,41; OUT (F0),A; HALT through BasicChipset',
    [{ port: 0x41F0, value: 0x41 }], writes, 'design-limitation');
}

// Verify the checked-in ROM bytes against the checked-in ASM and font include.
// The generator itself is not run because it writes tracked source files.
{
  const kernel = path.join(repo, 'packages/firmware-z80-basic/asm/kernel.asm');
  const compiled = assemble(await readFile(kernel, 'utf8'), {
    filename: kernel, addressRange: { start: 0, end: 0xFFFF },
    includeResolver: (from, relative) => {
      const filename = path.resolve(path.dirname(from), relative);
      return { filename, source: readFileSync(filename, 'utf8') };
    },
  });
  record('CONTROL-firmware-image', 'Assemble checked-in kernel.asm and includes; compare to BASIC_INTERPRETER_ROM_IMAGE',
    { ok: true, bytesEqual: true }, { ok: compiled.ok, bytesEqual: Buffer.from(compiled.binary).equals(Buffer.from(BASIC_INTERPRETER_ROM_IMAGE)) }, 'control');
}

const report = {
  auditedCommit: execFileSync('git', ['-C', repo, 'rev-parse', 'HEAD'], { encoding: 'utf8' }).trim(),
  node: process.version, platform: `${process.platform}/${process.arch}`,
  note: 'matchesExpected=false means a reproduced discrepancy, not a passing compatibility test. No emulator source is changed.',
  observations,
};
await writeFile(path.join(output, 'observations.json'), `${JSON.stringify(report, null, 2)}\n`);
console.log(JSON.stringify(report, null, 2));
