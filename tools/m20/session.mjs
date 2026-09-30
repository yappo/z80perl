// Historical ABI 21 regression fixture. The standard CLI/Web use bank-session.
import {sourceOptions} from '../shared/current-input.mjs';
import {inspectResult} from '../shared/current-inspect.mjs';
import {PinMachine} from '../shared/pin-machine.mjs';

// Browser and test entry point. Only the Z80 consumes/compiles source.
export class ExecutionSession {
  constructor(metadata, binary, source, { maxTstates = 20_000_000, sliceTstates = 25_000 } = {}) {
    this.metadata = metadata;
    this.inputOptions = sourceOptions;
    this.inspect = inspectResult;
    this.source = source;
    this.bytes = new TextEncoder().encode(source);
    this.sliceTstates = sliceTstates;
    this.machine = new PinMachine({ binary, origin: metadata.origin, entry: metadata.entry },
      { ...this.inputOptions(this.bytes, metadata.symbols), maxTstates });
    this.status = 'ready'; this.mode = 'run'; this.pauseReason = null;
  }
  start(mode = 'run') {
    if (this.machine.done) return;
    if (!['run', 'compile', 'op'].includes(mode)) throw new Error('Unknown execution mode');
    this.mode = mode; this.status = 'running'; this.pauseReason = null;
    this.targetTrace = this.machine.traceCount + 1;
  }
  reachedTarget = m => this.mode === 'compile' ? m.phase === 2 : this.mode === 'op' ? m.traceCount >= this.targetTrace : false;
  advance() {
    if (this.status !== 'running') return;
    this.machine.advance(this.sliceTstates, this.reachedTarget);
    if (this.machine.done) this.status = this.machine.termination;
    else if (this.reachedTarget(this.machine)) {
      this.status = 'paused'; this.pauseReason = this.mode === 'compile' ? 'compiled' : 'op';
    }
  }
  pause() { if (this.status === 'running') { this.status = 'paused'; this.pauseReason = 'manual'; } }
  stop() { this.machine.stop(); this.status = this.machine.termination; this.pauseReason = null; }
  snapshot() {
    const s = this.metadata.symbols, r = this.machine.result(), word = a => r.memory[a] | r.memory[a + 1] << 8;
    const initialized = r.phases.some(p => p.phase === 4), compiled = r.phases.some(p => p.phase === 1);
    const executed = r.phases.some(p => p.phase === 2);
    const observed = initialized ? this.inspect({ ...r, symbols: s, source: this.bytes }) : {
      stdout: '', stderr: '', tokens: [], reductions: [], ops: [], svs: [], trace: [], phases: [],
      opCount: 0, svCount: 0, root: 0, entry: 0, constantBytes: 0, traceCount: 0, probeCount: 0,
      parserHighWaterBytes: null, valueHighWaterBytes: null, cpuHighWaterBytes: null,
      tstates: r.state.tstates, exitCode: r.exitCode, fault: r.fault, termination: r.termination };
    const sp = executed ? word(s.VALUE_SP) : s.VALUE_BASE;
    const safeSp = sp >= s.VALUE_BASE && sp <= s.VALUE_END && (sp - s.VALUE_BASE) % 2 === 0;
    const valueStack = safeSp ? Array.from({ length: (sp - s.VALUE_BASE) / 2 }, (_, i) => word(s.VALUE_BASE + i * 2)) : [];
    return { ...observed, source: this.source, sourceBytes: this.bytes.length,
      stdoutBytes: [...r.stdout], stderrBytes: [...r.stderr], status: this.status,
      mode: this.mode, pauseReason: this.pauseReason, compiled, phase: this.machine.phase,
      currentOp: executed ? word(s.CURRENT_OP) : 0,
      currentLine: r.exitCode && initialized ? word(s.ERROR_LINE) :
        executed ? observed.ops.find(op => op.id === word(s.CURRENT_OP))?.line ?? null : observed.tokens.at(-1)?.line ?? null,
      registers: r.state.registers, valueStack, maxTstates: this.machine.options.maxTstates,
      parserBytes: initialized && word(s.PARSER_SP) >= s.PARSER_BASE ? word(s.PARSER_SP) - s.PARSER_BASE : 0,
      stdoutByteCount: r.stdout.length, stderrByteCount: r.stderr.length,
      build: { binarySha256: this.metadata.binarySha256, perl: this.metadata.perl, stage: this.metadata.stage } };
  }
}
