// Run every selected input from an independent copy of one prepared machine.
// A failed assertion or failed child process must not suppress later inputs.
import fs from 'node:fs';
import path from 'node:path';
import {spawn} from 'node:child_process';
import {fileURLToPath} from 'node:url';
import {cases} from './cases.mjs';

const [snapshot, directory, ...requested] = process.argv.slice(2);
if (!snapshot || !directory) {
  throw Error('Usage: run-prepared-batch.mjs SNAPSHOT OUTPUT_DIRECTORY [TEST_PATH ...]');
}
// A missing shared prerequisite is a batch setup error, not one failure per test.
fs.accessSync(snapshot, fs.constants.R_OK);
fs.accessSync(snapshot + '.manifest.json', fs.constants.R_OK);
fs.mkdirSync(directory, {recursive: true});
const inputs = requested.length ? requested : Object.keys(cases).map(name => `m59/${name}.pl`);
const jobs = Number(process.env.PERL_TEST_JOBS ?? 2);
if (!Number.isSafeInteger(jobs) || jobs < 1) throw Error('PERL_TEST_JOBS must be a positive integer');
const runner = fileURLToPath(new URL('./run-prepared.mjs', import.meta.url));
const results = new Array(inputs.length).fill(null);
let completed = 0, next = 0;
async function runOne(index) {
  const testPath = inputs[index];
  const stem = String(index + 1).padStart(2, '0') + '-' + path.basename(testPath).replace(/[^A-Za-z0-9_.-]/g, '_');
  const output = path.join(directory, stem + '.json');
  // Do not accidentally reuse a prior result if this child fails before writing.
  fs.rmSync(output, {force: true});
  const log = fs.openSync(path.join(directory, stem + '.log'), 'w');
  console.log(`Running ${index + 1}/${inputs.length}: ${testPath}`);
  let child;
  try {
    const env = {...process.env};
    delete env.M59_RESUME; // Each selected test starts at the shared boundary.
    child = await new Promise(resolve => {
      const worker = spawn(process.execPath, [runner, snapshot, testPath, output], {
        env, stdio: ['ignore', log, log],
      });
      let error = null;
      worker.on('error', value => { error = value; });
      worker.on('close', (status, signal) => resolve({status, signal, error}));
    });
  } catch (error) {
    child = {status: null, signal: null, error};
  } finally {
    fs.closeSync(log);
  }
  let report = null, error = child.error?.message ?? null;
  if (fs.existsSync(output)) {
    try { report = JSON.parse(fs.readFileSync(output, 'utf8')); }
    catch (e) { error = e.message; }
  }
  const passed = child.status === 0 && !child.signal && !error && report?.passed === true;
  results[index] = {testPath, result: path.basename(output), processExit: child.status,
    signal: child.signal, error, passed, checks: report?.checks ?? null};
  completed++;
  // Keep completed results even if a later test is interrupted.
  fs.writeFileSync(path.join(directory, 'batch.json'), JSON.stringify({
    selected: inputs, completed, results,
  }, null, 2) + '\n');
  console.log(`${passed ? 'PASS' : 'FAIL'}: ${testPath}`);
}
// Limit memory and CPU contention, while allowing independent tests to overlap.
await Promise.all(Array.from({length: Math.min(jobs, inputs.length)}, async () => {
  while (next < inputs.length) await runOne(next++);
}));
process.exitCode = results.every(result => result.passed) ? 0 : 1;
