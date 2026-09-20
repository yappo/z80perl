import fs from 'node:fs';
import { runSource, inspectResult } from '../../build/m2/tools.mjs';

const input = 'examples/m2/hello.pl';
const result = runSource(fs.readFileSync(input));
const report = inspectResult(result);
const phaseTime = n => report.phases.find(p => p.phase === n)?.tstates;
report.input = input;
report.source = fs.readFileSync(input, 'ascii');
report.compilePhaseTstates = phaseTime(1) === undefined ? null : phaseTime(1) - phaseTime(4);
report.runPhaseTstates = phaseTime(3) === undefined ? null : phaseTime(3) - phaseTime(2);
report.traceEnabled = true;
fs.writeFileSync('build/m2/demo-result.json', JSON.stringify(report, null, 2) + '\n');
process.stdout.write(result.stdout);
process.stderr.write(result.stderr);
console.log(JSON.stringify({ termination: report.termination, exitCode: report.exitCode,
  tstates: report.tstates, opTrace: report.trace.map(t => t.id) }));
if (result.termination !== 'normal' || result.fault !== null) process.exitCode = 1;
