// Shared browser/Node pin bus. No parser, OP handler, allocator or ownership policy.
import { Z80Cpu } from '../../z80emuweb/packages/core-z80/src/z80-cpu.ts';
import { MemoryController, standardMemoryProfile } from './memory-controller.mjs';
import { ByteInput } from './byte-input.mjs';
import { StorageDevice } from './storage-device.mjs';
import { StandardInput } from './standard-input.mjs';
import { ClockDevice } from './clock-device.mjs';

// Conservative union of unprefixed and prefixed opcode bytes which may
// write SP. A prefix keeps sampling enabled until the next fetch is known.
const stackOpcode = new Uint8Array(256);
for (const byte of [0x31, 0x33, 0x3b, 0xf9, 0x7b, 0xed, 0xdd, 0xfd, 0xcb,
                    0xc9, 0xcd, 0x45, 0x4d, 0x55, 0x5d, 0x65, 0x6d, 0x75, 0x7d]) {
  stackOpcode[byte] = 1;
}
for (let byte = 0; byte < 256; byte++) {
  // Conditional RET/CALL, RST, and register-pair PUSH/POP.
  if ([0xc0, 0xc4, 0xc7].includes(byte & 0xc7) || [0xc1, 0xc5].includes(byte & 0xcf)) {
    stackOpcode[byte] = 1;
  }
}

export class PerlComputer {
  constructor({ memory = new MemoryController(standardMemoryProfile()), entry = 0,
    maxTstates = 20_000_000, traceLimit = 4096, readIo = null, observeBus = null, observePhase = null, input = new ByteInput(), storage = new StorageDevice(), stdin = new StandardInput(), clock = new ClockDevice() } = {}) {
    if (!(memory instanceof MemoryController) || !(input instanceof ByteInput) || !(storage instanceof StorageDevice) || !(stdin instanceof StandardInput) || !(clock instanceof ClockDevice) || !Number.isInteger(entry) || entry < 0 || entry > 65535 ||
        !Number.isSafeInteger(maxTstates) || maxTstates < 1 || !Number.isSafeInteger(traceLimit) || traceLimit < 0) throw Error('Invalid machine configuration');
    this.memory = memory;
    this.input = input;
    this.storage = storage; this.stdin = stdin; this.clock = clock;
    const owners=[memory,input,storage,stdin,clock];
    for(let p=0;p<256;p++)if(owners.filter(d=>d.ownsPort(p)).length>1||p>=0xf0&&owners.some(d=>d.ownsPort(p)))throw Error('Overlapping device ports');
    this.options = { maxTstates, traceLimit, readIo, observeBus, observePhase };
    this.cpu = new Z80Cpu({ strictUnsupportedOpcodes: true });
    const initial = this.cpu.getState(); initial.registers.pc = entry; this.cpu.loadState(initial);
    this.clearObservation();
  }
  clearObservation() {
    this.pins = this.cpu.getPinsOut(); this.previousWrite = false; this.readLatch = null;
    this.stdout = []; this.stderr = []; this.io = []; this.trace = []; this.phases = [];
    this.writes = new Map(); this.traceLow = 0; this.traceUpper = 0; this.traceTop = 0; this.traceCount = 0; this.phase = 0;
    this.exitCode = null; this.termination = null; this.fault = null; this.minSp = 65536;
    this.memoryWrites = 0; this.bankWrites = 0; this.ioReads = 0;
  }
  get done() { return this.termination !== null; }
  reset() { this.cpu.reset(); this.memory.reset(); this.input.reset(); this.storage.reset(); this.stdin.reset(); this.clock.reset(); this.clearObservation(); }
  observe() {
    const p = this.pins;
    const writing = !!(p.wr && (p.mreq || p.iorq) && p.dataOut !== null);
    if (writing && !this.previousWrite) {
      const address = p.addr & 65535, value = p.dataOut & 255;
      if (p.mreq) {
        const key = this.memory.physicalAddress(address);
        this.memory.write(address, value); this.memoryWrites++;
        this.writes.set(key, (this.writes.get(key) ?? 0) + 1);
        if (this.options.observeBus) {
          const { registers, tstates } = this.cpu.getState();
          this.options.observeBus({ kind: 'memory-write', address, value, page: Math.floor(key / 4096), offset: key & 4095, pc: registers.pc, tstates });
        }
      } else {
        const port = address & 255;
        if (this.memory.output(address, value)) this.bankWrites++;
        else if (this.storage.output(address,value)) { /* One byte transaction. */ }
        else if (this.clock.output(address,value)) { /* Capture command only. */ }
        else if (port === 0xf0) this.stdout.push(value);
        else if (port === 0xf1) this.stderr.push(value);
        else if (port === 0xf2) {
          if (this.exitCode !== null) throw Error('Duplicate exit notification');
          this.exitCode = value;
        } else if (port === 0xf3) this.traceLow = value;
        else if (port === 0xf4) {
          this.traceCount++;
          if (this.trace.length < this.options.traceLimit) {
            const { registers, tstates } = this.cpu.getState();
            this.trace.push({ id: this.traceLow + value * 256 + this.traceUpper * 65536 + this.traceTop * 16777216, tstates, pc: registers.pc, cpuSp: registers.sp });
          }
        } else if (port === 0xf5) {
          this.phase = value;
          const event = { phase: value, tstates: this.cpu.getState().tstates };
          this.phases.push(event);
          this.options.observePhase?.(event);
        }
        else if (port === 0xf8) this.traceUpper = value;
        else if (port === 0xf9) this.traceTop = value;
        if (this.io.length < this.options.traceLimit || this.options.observeBus) {
          const { registers, tstates } = this.cpu.getState();
          const event = { kind: 'io-write', address, port, value, pc: registers.pc, tstates, mapping: this.memory.mapping };
          if (this.io.length < this.options.traceLimit) this.io.push(event);
          this.options.observeBus?.(event);
        }
      }
    }
    this.previousWrite = writing;
    if(p.mreq&&p.rd&&this.options.observeBus) this.options.observeBus({kind:'memory-read',address:p.addr,...this.memory.locate(p.addr),tstates:this.cpu.getState().tstates});
    // A consuming device read occurs once, despite multiple active bus T-states.
    const reading = p.iorq && p.rd;
    if (!reading) this.readLatch = null;
    else if (this.readLatch === null) {
      this.readLatch = this.memory.ownsPort(p.addr) ? this.memory.input(p.addr) : this.input.ownsPort(p.addr) ? this.input.input(p.addr) : this.storage.ownsPort(p.addr) ? this.storage.input(p.addr) : this.stdin.ownsPort(p.addr) ? this.stdin.input(p.addr) : this.clock.ownsPort(p.addr) ? this.clock.input(p.addr) : (this.options.readIo?.(p.addr) ?? 255) & 255;
      this.ioReads++;
    }
  }
  // Ordinary execution samples registers at observable bus transitions and
  // slice endpoints. Bus pins and consuming device reads still run every tick.
  // Debugger predicates and external callbacks use the exact per-tick path.
  advance(budget = 25000, until, untilEvent) {
    if (!Number.isSafeInteger(budget) || budget < 1) throw Error('Invalid execution slice');
    // OP, phase and stdout predicates change only on an output event.
    // Keep arbitrary debugger predicates on the exact per-tick path.
    let traceCount = this.traceCount, phaseCount = this.phases.length, outputLength = this.stdout.length;
    const eventReached = untilEvent ? () => {
      if (this.traceCount === traceCount && this.phases.length === phaseCount && this.stdout.length === outputLength) return false;
      traceCount = this.traceCount; phaseCount = this.phases.length; outputLength = this.stdout.length;
      return untilEvent(this);
    } : null;
    if (until || this.options.observeBus || this.options.readIo || this.instructionObserver) return this.advanceObserved(budget,
      eventReached ? m => until?.(m) || eventReached() : until);
    let ticks = 0, tstates = this.cpu.getState().tstates;
    let previousBus = -2, previousM1 = false, haltCandidate = false, stackActive = true;
    const input = { data: 255, wait: false, int: false, nmi: false, busrq: false, reset: false };
    let pins = this.pins;
    const cpu = this.cpu, mem = this.memory, limit = this.options.maxTstates;
    try {
      while (!this.done) {
        const p = pins;
        if (p.iorq) {
          this.pins = p;
          this.observe();
        } else {
          this.readLatch = null;
          if (p.wr && p.mreq && p.dataOut !== null) {
            if (!this.previousWrite) {
              const key = mem.physicalAddress(p.addr);
              mem.write(p.addr, p.dataOut);
              this.memoryWrites++;
              this.writes.set(key, (this.writes.get(key) ?? 0) + 1);
            }
            this.previousWrite = true;
          } else {
            this.previousWrite = false;
          }
        }
        const bus = p.mreq ? (p.addr & 65535) | (p.rd ? 0x10000 : 0) | (p.wr ? 0x20000 : 0) : -1;
        // PUSH/POP can expose an intermediate SP between memory cycles.
        // Inspect each new memory cycle, not only the next opcode fetch.
        if (!ticks || (stackActive && ((p.m1 && !previousM1) || (bus !== -1 && bus !== previousBus))) ||
            haltCandidate || p.halt || ticks >= budget || tstates >= limit) {
          const state = cpu.getState();
          tstates = state.tstates;
          if (state.registers.sp >= 0xf000) this.minSp = Math.min(this.minSp, state.registers.sp);
          if (state.halted && state.queueDepth === 0) {
            this.termination = this.exitCode === null ? 'halt-without-exit' : this.exitCode ? 'abnormal' : 'normal'; break;
          }
          if (!state.queueDepth) haltCandidate = false;
        }
        previousBus = bus; previousM1 = p.m1;
        if (tstates >= limit) { this.termination = 'timeout'; break; }
        if (eventReached?.()) break;
        if (ticks >= budget) break;
        input.data = p.rd ? p.mreq ? mem.read(p.addr) : p.iorq ? this.readLatch ?? 255 : 255 : 255;
        // HALT becomes effective before the HALT pin's next fetch cycle.
        // A candidate byte triggers public-state checks until that boundary.
        if (p.m1 && p.mreq && p.rd) {
          stackActive = stackOpcode[input.data];
          if (input.data === 0x76) haltCandidate = true;
        }
        pins = cpu.tick(input); tstates++; ticks++;
      }
    } catch (error) { this.fault = String(error.message ?? error); this.termination = 'machine-fault'; }
    this.pins = pins;
    return ticks;
  }
  advanceObserved(budget = 25000, until) {
    if (!Number.isSafeInteger(budget) || budget < 1) throw Error('Invalid execution slice');
    let ticks = 0;
    try {
      while (!this.done) {
        this.observe();
        const state = this.cpu.getState();
        // The last tick of an instruction empties the micro-op queue, including
        // for prefixed opcodes. A slice can end here and restart at the same
        // T-state; only the slice which actually executed the tick reports it.
        if (ticks && !state.queueDepth) this.instructionObserver?.complete(state);
        if (state.registers.sp >= 0xf000) this.minSp = Math.min(this.minSp, state.registers.sp);
        if (state.halted && state.queueDepth === 0) {
          this.termination = this.exitCode === null ? 'halt-without-exit' : this.exitCode ? 'abnormal' : 'normal'; break;
        }
        if (state.tstates >= this.options.maxTstates) { this.termination = 'timeout'; break; }
        if (ticks >= budget || until?.(this)) break;
        const p = this.pins;
        const data = p.rd ? p.mreq ? this.memory.read(p.addr) : p.iorq ? this.readLatch ?? 255 : 255 : 255;
        this.instructionObserver?.bus(p, data);
        this.pins = this.cpu.tick({ data, wait: false, int: false, nmi: false, busrq: false, reset: false });
        ticks++;
      }
    } catch (error) { this.fault = String(error.message ?? error); this.termination = 'machine-fault'; }
    return ticks;
  }
  run() { while (!this.done) this.advance(); return this; }
  stop() { if (!this.done) this.termination = 'stopped'; }
  snapshot() {
    this.observe(); const cpu = this.cpu.getState();
    if (this.options.readIo || cpu.queueDepth || cpu.iff1 || cpu.iff2 || cpu.pendingNmi || cpu.pendingInt || cpu.halted || this.done) throw Error('Snapshot requires an inactive-interrupt instruction boundary and built-in devices');
    return { version: 5, cpu, memory: this.memory.snapshot(), input: this.input.snapshot(), storage:this.storage.snapshot(), stdin:this.stdin.snapshot(), clock:this.clock.snapshot(), options: { maxTstates: this.options.maxTstates, traceLimit: this.options.traceLimit },
      observation: Object.fromEntries(['stdout','stderr','io','trace','phases','writes','traceLow','traceUpper','traceTop','traceCount','phase','exitCode','minSp','memoryWrites','bankWrites','ioReads'].map(k => [k, structuredClone(this[k])])) };
  }
  static restore(saved, {clockNow} = {}) {
    if (saved?.version !== 5 || saved.cpu?.queueDepth || saved.cpu?.iff1 || saved.cpu?.iff2 || saved.cpu?.pendingNmi || saved.cpu?.pendingInt || saved.cpu?.halted) throw Error('Invalid machine snapshot boundary');
    const machine = new PerlComputer({ ...saved.options, memory: MemoryController.restore(saved.memory), input: ByteInput.restore(saved.input), storage:StorageDevice.restore(saved.storage), stdin:StandardInput.restore(saved.stdin), clock:ClockDevice.restore(saved.clock,clockNow?{now:clockNow}:undefined) });
    machine.cpu.loadState(saved.cpu); machine.pins = machine.cpu.getPinsOut();
    for (const k of ['stdout','stderr','io','trace','phases','writes','traceLow','traceUpper','traceTop','traceCount','phase','exitCode','minSp','memoryWrites','bankWrites','ioReads']) machine[k] = structuredClone(saved.observation[k]);
    return machine;
  }
  result() {
    return { state: this.cpu.getState(), stdout: Uint8Array.from(this.stdout), stderr: Uint8Array.from(this.stderr),
      exitCode: this.exitCode, termination: this.termination, fault: this.fault, io: this.io, trace: this.trace,
      traceCount: this.traceCount, phases: this.phases, minSp: this.minSp, mapping: this.memory.mapping,
      memoryWrites: this.memoryWrites, bankWrites: this.bankWrites, ioReads: this.ioReads };
  }
}
