// B0 measurement fixture. It is not yet the CLI/Web machine (B1/B6).
// The device knows bytes/pages only; software policies run in Z80 instructions.
import { Z80Cpu } from '../../z80emuweb/packages/core-z80/src/z80-cpu.ts';

export class ProbeMemory {
  constructor({ pageBytes = 4096, ramPages = 256, romPages = 64 } = {}) {
    if (![4096, 8192].includes(pageBytes)) throw Error('Unsupported probe page size');
    if (!Number.isInteger(ramPages) || ramPages < 16 || ramPages > 0x8000 ||
        !Number.isInteger(romPages) || romPages < 4 || romPages > 0x8000) throw Error('Invalid probe profile');
    this.pageBytes = pageBytes;
    this.ramPages = ramPages;
    this.romPages = romPages;
    this.pages = new Map();
    for (let p = 0; p < ramPages; p++) this.pages.set(p, { rom: false, bytes: new Uint8Array(pageBytes) });
    for (let p = 0; p < romPages; p++) this.pages.set(0x8000 + p, { rom: true, bytes: new Uint8Array(pageBytes).fill(0xff) });
    this.resetMap = Uint16Array.from({ length: 65536 / pageBytes }, (_, w) => w < 8192 / pageBytes ? 0x8000 + w : w);
    this.reset();
  }
  reset() { this.mapping = this.resetMap.slice(); }
  locate(address) {
    if (!Number.isInteger(address) || address < 0 || address > 65535) throw Error('Invalid CPU address');
    return { page: this.mapping[Math.floor(address / this.pageBytes)], offset: address % this.pageBytes };
  }
  read(address) {
    const { page, offset } = this.locate(address);
    return this.pages.get(page)?.bytes[offset] ?? 0xff;
  }
  write(address, byte) {
    const { page, offset } = this.locate(address), record = this.pages.get(page);
    if (record && !record.rom) record.bytes[offset] = byte;
  }
  ownsPort(address) { const port = address & 255; return port >= 0x80 && port < 0x80 + this.mapping.length * 2; }
  input(address) {
    if (!this.ownsPort(address)) throw Error('Unconnected probe input port');
    const index = (address & 255) - 0x80;
    return (this.mapping[index >> 1] >> ((index & 1) * 8)) & 255;
  }
  output(address, byte) {
    if (!this.ownsPort(address)) throw Error('Unconnected probe output port');
    const index = (address & 255) - 0x80, shift = (index & 1) * 8;
    this.mapping[index >> 1] = (this.mapping[index >> 1] & (0xffff ^ (255 << shift))) | ((byte & 255) << shift);
  }
  // Loader only. A CPU write must go through write(), including ROM attempts.
  load(page, offset, bytes) {
    const record = this.pages.get(page);
    if (!record || offset < 0 || offset + bytes.length > this.pageBytes) throw Error('Image outside installed page');
    record.bytes.set(bytes, offset);
  }
  loadVisible(image) {
    for (let i = 0; i < image.binary.length; i++) {
      const { page, offset } = this.locate(image.origin + i);
      this.load(page, offset, image.binary.subarray(i, i + 1));
    }
  }
  snapshot() {
    return { pageBytes: this.pageBytes, ramPages: this.ramPages, romPages: this.romPages,
      mapping: [...this.mapping], pages: [...this.pages].map(([id, p]) => [id, p.bytes.slice()]) };
  }
  static restore(saved) {
    const memory = new ProbeMemory(saved);
    memory.mapping.set(saved.mapping);
    for (const [id, bytes] of saved.pages) memory.load(id, 0, bytes);
    return memory;
  }
}

export class ProbeMachine {
  constructor(memory, { entry = 0, maxTstates = 2_000_000 } = {}) {
    this.memory = memory;
    this.cpu = new Z80Cpu({ strictUnsupportedOpcodes: true });
    const state = this.cpu.getState();
    state.registers.pc = entry;
    this.cpu.loadState(state);
    this.pins = this.cpu.getPinsOut();
    this.previousWrite = false;
    this.io = []; this.writes = []; this.boundaries = [];
    this.maxTstates = maxTstates;
    this.minSp = 65536;
  }
  observe() {
    const p = this.pins, state = this.cpu.getState();
    if (state.registers.sp >= 0xe000) this.minSp = Math.min(this.minSp, state.registers.sp);
    const active = !!(p.wr && (p.mreq || p.iorq) && p.dataOut !== null);
    if (active && !this.previousWrite) {
      if (p.mreq) {
        this.writes.push({ address: p.addr, value: p.dataOut, ...this.memory.locate(p.addr), tstates: state.tstates });
        this.memory.write(p.addr, p.dataOut);
      } else {
        if (this.memory.ownsPort(p.addr)) this.memory.output(p.addr, p.dataOut);
        else if (![0xf0, 0xf2, 0xf6].includes(p.addr & 255)) throw Error('Unconnected probe output');
        this.io.push({ address: p.addr, port: p.addr & 255, value: p.dataOut,
          tstates: state.tstates, pc: state.registers.pc, mapping: [...this.memory.mapping] });
      }
    }
    this.previousWrite = active;
  }
  tick() {
    this.observe();
    const s = this.cpu.getState();
    if (s.tstates >= this.maxTstates) throw Error('Probe T-state limit');
    if (s.queueDepth === 0) this.boundaries.push({ pc: s.registers.pc, tstates: s.tstates, sp: s.registers.sp });
    const p = this.pins;
    const data = p.rd ? p.mreq ? this.memory.read(p.addr) : p.iorq ? this.memory.input(p.addr) : 0xff : 0xff;
    this.pins = this.cpu.tick({ data, wait: false, int: false, nmi: false, busrq: false, reset: false });
    this.observe();
  }
  run(until = () => false) {
    while (!this.cpu.getState().halted && !until(this)) this.tick();
    return this;
  }
  // B0 tests only: instruction boundary, interrupts disabled, no external signals.
  snapshot() {
    this.observe();
    const cpu = this.cpu.getState();
    if (cpu.queueDepth || cpu.iff1 || cpu.iff2 || cpu.pendingNmi || cpu.pendingInt || cpu.halted) {
      throw Error('Snapshot requires an inactive-interrupt, non-HALT instruction boundary');
    }
    return { cpu, memory: this.memory.snapshot(), io: structuredClone(this.io), writes: structuredClone(this.writes),
      boundaries: structuredClone(this.boundaries), minSp: this.minSp, maxTstates: this.maxTstates };
  }
  static restore(saved) {
    const machine = new ProbeMachine(ProbeMemory.restore(saved.memory), saved);
    machine.cpu.loadState(saved.cpu);
    machine.pins = machine.cpu.getPinsOut();
    for (const key of ['io', 'writes', 'boundaries']) machine[key] = structuredClone(saved[key]);
    machine.minSp = saved.minSp;
    return machine;
  }
}
