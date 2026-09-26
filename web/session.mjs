import { m20Options } from '../tools/shared/m20-input.mjs';
import { inspectResult as inspectM20 } from '../tools/shared/m20-inspect.mjs';
import { m19Options } from '../tools/shared/m19-input.mjs';
import { inspectResult as inspectM19 } from '../tools/shared/m19-inspect.mjs';
import { m18Options } from '../tools/shared/m18-input.mjs';
import { inspectResult as inspectM18 } from '../tools/shared/m18-inspect.mjs';
import {m17Options} from '../tools/shared/m17-input.mjs';
import {inspectResult as inspectM17} from '../tools/shared/m17-inspect.mjs';
import {m16Options} from '../tools/shared/m16-input.mjs';
import {inspectResult as inspectM16} from '../tools/shared/m16-inspect.mjs';
import {m15Options} from '../tools/shared/m15-input.mjs';
import {inspectResult as inspectM15} from '../tools/shared/m15-inspect.mjs';
import {m14Options} from '../tools/shared/m14-input.mjs';
import {inspectResult as inspectM14} from '../tools/shared/m14-inspect.mjs';
import { PinMachine } from '../tools/shared/pin-machine.mjs';
import { m2Options } from '../tools/shared/m2-input.mjs';
import { inspectResult as inspectM2 } from '../tools/shared/m2-inspect.mjs';

import { m3Options } from '../tools/shared/m3-input.mjs';
import { inspectResult as inspectM3 } from '../tools/shared/m3-inspect.mjs';

import { m6Options } from '../tools/shared/m6-input.mjs';
import { m4Options } from '../tools/shared/m4-input.mjs';
import { inspectResult as inspectM4 } from '../tools/shared/m4-inspect.mjs';

import { m9Options } from '../tools/shared/m9-input.mjs';
import { inspectResult as inspectM9 } from '../tools/shared/m9-inspect.mjs';

import { m10Options } from '../tools/shared/m10-input.mjs';
import { inspectResult as inspectM10 } from '../tools/shared/m10-inspect.mjs';

import { m11Options } from '../tools/shared/m11-input.mjs';
import { inspectResult as inspectM11 } from '../tools/shared/m11-inspect.mjs';

import {m13Options} from '../tools/shared/m13-input.mjs';
import {inspectResult as inspectM13} from '../tools/shared/m13-inspect.mjs';
import {m12Options} from '../tools/shared/m12-input.mjs';
import {inspectResult as inspectM12} from '../tools/shared/m12-inspect.mjs';

// Browser and test entry point. Only the Z80 consumes/compiles source.
export class ExecutionSession {
  constructor(metadata, binary, source, { maxTstates = 20_000_000, sliceTstates = 25_000 } = {}) {
    this.metadata = metadata;
    this.inputOptions = metadata.stage === 'M20' ? m20Options : metadata.stage === 'M19' ? m19Options : metadata.stage === 'M18' ? m18Options : metadata.stage === 'M17' ? m17Options : metadata.stage === 'M16' ? m16Options : metadata.stage === 'M15' ? m15Options : metadata.stage === 'M14' ? m14Options : metadata.stage === 'M13' ? m13Options : metadata.stage === 'M12' ? m12Options : metadata.stage === 'M11' ? m11Options : metadata.stage === 'M10' ? m10Options : metadata.stage === 'M9' ? m9Options : ['M6','M8'].includes(metadata.stage) ? m6Options : ['M4','M5'].includes(metadata.stage) ? m4Options : metadata.stage === 'M3' ? m3Options : m2Options;
    this.inspect = metadata.stage === 'M20' ? inspectM20 : metadata.stage === 'M19' ? inspectM19 : metadata.stage === 'M18' ? inspectM18 : metadata.stage === 'M17' ? inspectM17 : metadata.stage === 'M16' ? inspectM16 : metadata.stage === 'M15' ? inspectM15 : metadata.stage === 'M14' ? inspectM14 : metadata.stage === 'M13' ? inspectM13 : metadata.stage === 'M12' ? inspectM12 : metadata.stage === 'M11' ? inspectM11 : metadata.stage === 'M10' ? inspectM10 : metadata.stage === 'M9' ? inspectM9 : ['M4','M5','M6','M8'].includes(metadata.stage) ? inspectM4 : metadata.stage === 'M3' ? inspectM3 : inspectM2;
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
      registers: r.state.registers, valueStack,
      parserBytes: initialized && word(s.PARSER_SP) >= s.PARSER_BASE ? word(s.PARSER_SP) - s.PARSER_BASE : 0,
      stdoutByteCount: r.stdout.length, stderrByteCount: r.stderr.length,
      build: { binarySha256: this.metadata.binarySha256, perl: this.metadata.perl, stage: this.metadata.stage ?? 'M2' } };
  }
}
