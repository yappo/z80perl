// Portable pin bus: no Node APIs, Perl parsing, or OP execution here.
import { Z80Cpu } from '../../z80emuweb/packages/core-z80/src/z80-cpu.ts';

export const PORT = Object.freeze({ stdout: 0xf0, stderr: 0xf1, exit: 0xf2,
  traceLow: 0xf3, traceHigh: 0xf4, phase: 0xf5 });

export class PinMachine {
  constructor(image, { maxTstates = 1_000_000, traceLimit = 4096,
    memoryFill = 0, prepareMemory, writableRanges, compileReadOnlyRanges = [], probePorts = {}, stackPhases = [2] } = {}) {
    if (!Number.isSafeInteger(maxTstates) || maxTstates < 1) throw new Error('Invalid T-state budget');
    this.options = { maxTstates, traceLimit, writableRanges, compileReadOnlyRanges, probePorts, stackPhases };
    this.memory = new Uint8Array(65536).fill(memoryFill);
    if (image.origin < 0 || image.origin + image.binary.length > this.memory.length) throw new Error('Image too large');
    this.memory.set(image.binary, image.origin);
    prepareMemory?.(this.memory);
    this.cpu = new Z80Cpu({ strictUnsupportedOpcodes: true });
    const initial = this.cpu.getState();
    initial.registers.pc = image.entry;
    this.cpu.loadState(initial);
    this.pins = this.cpu.getPinsOut();
    this.previousWrite = false;
    this.exitCode = null;
    this.phase = 0;
    this.traceLow = 0;
    this.traceCount = 0;
    this.probeCount = 0;
    this.minSp = null;
    this.termination = null;
    this.fault = null;
    this.ticks = 0;
    this.stdout = []; this.stderr = []; this.io = []; this.trace = [];
    this.phases = []; this.probes = []; this.writes = new Map();
  }

  get done() { return this.termination !== null; }

  // A slice ends on a bus observation or tick boundary. previousWrite survives
  // slices, so pausing in an OUT cycle cannot duplicate its side effect.
  advance(tickBudget = 50_000, until) {
    if (!Number.isSafeInteger(tickBudget) || tickBudget < 1) throw new Error('Invalid slice budget');
    let advanced = 0;
    try {
      while (!this.done) {
        this.observe();
        if (this.pins.halt) {
          this.termination = this.exitCode === null ? 'halt-without-exit' : this.exitCode === 0 ? 'normal' : 'abnormal';
          break;
        }
        if (this.ticks === this.options.maxTstates) { this.termination = 'timeout'; break; }
        if (until?.(this) || advanced >= tickBudget) break;
        const data = this.pins.mreq && this.pins.rd ? this.memory[this.pins.addr & 65535] : 0xff;
        this.pins = this.cpu.tick({ data, wait: false, int: false, nmi: false, busrq: false, reset: false });
        this.ticks++; advanced++;
      }
    } catch (error) {
      this.termination = 'machine-fault';
      this.fault = String(error.message ?? error);
    }
    return advanced;
  }

  observe() {
    const state = this.cpu.getState(), { pins, options } = this;
    if (options.stackPhases.includes(this.phase)) this.minSp = Math.min(this.minSp ?? 65536, state.registers.sp);
    const active = !!(pins.wr && (pins.mreq || pins.iorq) && pins.dataOut !== null);
    if (active && !this.previousWrite) {
      const value = pins.dataOut & 255, address = pins.addr & 65535;
      if (pins.mreq) {
        if (options.writableRanges && !options.writableRanges.some(([a, b]) => address >= a && address < b)) {
          throw new Error(`Write outside allowed RAM: ${address.toString(16)}`);
        }
        if (this.phase === 4 && options.compileReadOnlyRanges.some(([a,b]) => address >= a && address < b)) throw new Error(`Write into active compiler tables/code: ${address.toString(16)}`);
        this.memory[address] = value;
        this.writes.set(address, (this.writes.get(address) ?? 0) + 1);
      } else this.output(address, value, state);
    }
    this.previousWrite = active;
  }

  output(address, value, state) {
    const port = address & 255, { traceLimit, probePorts } = this.options;
    if (this.io.length < traceLimit) this.io.push({ tstates: state.tstates, address, port, value });
    if (port === PORT.stdout) this.stdout.push(value);
    else if (port === PORT.stderr) this.stderr.push(value);
    else if (port === PORT.exit) {
      if (this.exitCode !== null) throw new Error('Duplicate exit notification');
      this.exitCode = value;
    } else if (port === PORT.traceLow) this.traceLow = value;
    else if (port === PORT.traceHigh) {
      this.traceCount++;
      if (this.trace.length < traceLimit) this.trace.push({ id: this.traceLow | (value << 8),
        tstates: state.tstates, pc: state.registers.pc, cpuSp: state.registers.sp });
    } else if (port === PORT.phase) {
      this.phase = value;
      this.phases.push({ phase: value, tstates: state.tstates });
    } else if (probePorts[port]) {
      this.probeCount++;
      if (this.probes.length < traceLimit) this.probes.push({ port, value, tstates: state.tstates,
        fields: Object.fromEntries(Object.entries(probePorts[port]).map(([name, addr]) =>
          [name, this.memory[addr] | (this.memory[addr + 1] << 8)])) });
    } else throw new Error(`Unknown output port: ${port.toString(16)}`);
  }

  stop() { if (!this.done) this.termination = 'stopped'; }

  result() {
    return { memory: this.memory, writes: this.writes, stdout: Uint8Array.from(this.stdout), stderr: Uint8Array.from(this.stderr),
      termination: this.termination, exitCode: this.exitCode, fault: this.fault,
      trace: this.trace, traceCount: this.traceCount, traceTruncated: this.traceCount > this.trace.length,
      io: this.io, phases: this.phases, minSp: this.minSp, probes: this.probes,
      probeCount: this.probeCount, state: this.cpu.getState() };
  }
}
