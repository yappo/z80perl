// Only memory and I/O bus devices. No Perl parsing or OP execution here.
import { Z80Cpu } from '../../z80emuweb/packages/core-z80/src/z80-cpu.ts';

export const PORT = Object.freeze({ stdout: 0xf0, stderr: 0xf1, exit: 0xf2,
  traceLow: 0xf3, traceHigh: 0xf4, phase: 0xf5 });

export function runMachine(image, { maxTstates = 1_000_000, traceLimit = 4096,
  memoryFill = 0, prepareMemory, writableRanges, probePorts = {}, stackPhases = [2] } = {}) {
  if (!Number.isSafeInteger(maxTstates) || maxTstates < 1) throw new Error('Invalid T-state budget');
  const memory = new Uint8Array(65536).fill(memoryFill);
  if (image.origin < 0 || image.origin + image.binary.length > memory.length) throw new Error('Image too large');
  memory.set(image.binary, image.origin);
  prepareMemory?.(memory);
  const cpu = new Z80Cpu({ strictUnsupportedOpcodes: true });
  const initial = cpu.getState();
  initial.registers.pc = image.entry;
  cpu.loadState(initial);
  let pins = cpu.getPinsOut(), previousWrite = false, exitCode = null, phase = 0;
  let traceLow = 0, traceCount = 0, minSp = null, termination = 'timeout', fault = null;
  const stdout = [], stderr = [], io = [], trace = [], phases = [], probes = [];
  let probeCount = 0;
  const writes = new Map();
  try {
    for (let ticks = 0; ; ticks++) {
      const state = cpu.getState();
      if (stackPhases.includes(phase)) minSp = Math.min(minSp ?? 65536, state.registers.sp);
      const active = !!(pins.wr && (pins.mreq || pins.iorq) && pins.dataOut !== null);
      if (active && !previousWrite) {
        const value = pins.dataOut & 255, address = pins.addr & 65535;
        if (pins.mreq) {
          if (writableRanges && !writableRanges.some(([a, b]) => address >= a && address < b)) {
            throw new Error(`Write outside allowed RAM: ${address.toString(16)}`);
          }
          memory[address] = value;
          writes.set(address, (writes.get(address) ?? 0) + 1);
        } else {
          // OUT (n),A drives A on the high address bits; this device decodes low 8.
          const port = address & 255;
          if (io.length < traceLimit) io.push({ tstates: state.tstates, address, port, value });
          if (port === PORT.stdout) stdout.push(value);
          else if (port === PORT.stderr) stderr.push(value);
          else if (port === PORT.exit) {
            if (exitCode !== null) throw new Error('Duplicate exit notification');
            exitCode = value;
          } else if (port === PORT.traceLow) traceLow = value;
          else if (port === PORT.traceHigh) {
            traceCount++;
            if (trace.length < traceLimit) trace.push({ id: traceLow | (value << 8),
              tstates: state.tstates, pc: state.registers.pc, cpuSp: state.registers.sp });
          } else if (port === PORT.phase) {
            phase = value;
            phases.push({ phase, tstates: state.tstates });
          } else if (probePorts[port]) {
            // Read-only samples of addresses supplied by the assembly symbol map.
            // A probe never lexes source, creates OPs, or writes machine memory.
            probeCount++;
            if (probes.length < traceLimit) probes.push({ port, value, tstates: state.tstates,
              fields: Object.fromEntries(Object.entries(probePorts[port]).map(([name, addr]) =>
                [name, memory[addr] | (memory[addr + 1] << 8)])) });
          } else throw new Error(`Unknown output port: ${port.toString(16)}`);
        }
      }
      previousWrite = active;
      if (pins.halt) {
        termination = exitCode === null ? 'halt-without-exit' : exitCode === 0 ? 'normal' : 'abnormal';
        break;
      }
      if (ticks === maxTstates) break;
      const data = pins.mreq && pins.rd ? memory[pins.addr & 65535] : 0xff;
      pins = cpu.tick({ data, wait: false, int: false, nmi: false, busrq: false, reset: false });
    }
  } catch (error) {
    termination = 'machine-fault';
    fault = String(error.message ?? error);
  }
  return { memory, writes, stdout: Buffer.from(stdout), stderr: Buffer.from(stderr),
    termination, exitCode, fault, trace, traceCount, traceTruncated: traceCount > trace.length,
    io, phases, minSp, probes, probeCount, state: cpu.getState() };
}
