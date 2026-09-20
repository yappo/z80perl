import fs from 'node:fs';
import { assembleFile, symbolsOf, runMachine } from '../../build/m1/tools.mjs';

const image = assembleFile('examples/m1/hello.asm');
const s = symbolsOf(image);
const result = runMachine(image, { writableRanges: [[s.VALUE_BASE, s.VALUE_END],
  [s.VALUE_SP, s.STATE_END], [s.CPU_STACK_MIN, 65536]] });
const word = address => result.memory[address] | result.memory[address + 1] << 8;
const phase2 = result.phases.find(p => p.phase === 2)?.tstates;
const phase3 = result.phases.find(p => p.phase === 3)?.tstates;
const report = { input: 'examples/m1/hello.asm (hand-built OP tree)',
  stdout: result.stdout.toString('ascii'), stderr: result.stderr.toString('ascii'),
  termination: result.termination, exitCode: result.exitCode, fault: result.fault,
  tstates: result.state.tstates, phases: result.phases,
  runPhaseTstates: phase3 === undefined || phase2 === undefined ? null : phase3 - phase2,
  traceEnabled: true, trace: result.trace, traceCount: result.traceCount,
  valueStackFinalBytes: word(s.VALUE_SP) - s.VALUE_BASE,
  valueStackHighWaterBytes: word(s.VALUE_HIGH_WATER) - s.VALUE_BASE,
  cpuStackHighWaterBytes: result.minSp === null ? null : s.CPU_STACK_TOP - result.minSp,
  registers: result.state.registers };
fs.writeFileSync('build/m1/demo-result.json', JSON.stringify(report, null, 2) + '\n');
process.stdout.write(result.stdout);
process.stderr.write(result.stderr);
console.log(JSON.stringify({ termination: report.termination, exitCode: report.exitCode,
  tstates: report.tstates, opTrace: report.trace.map(x => x.id) }));
if (result.termination !== 'normal') process.exitCode = 1;
