// Capture actual command results and portable artifacts for milestone review.
import fs from 'node:fs';
import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';

const output = 'docs/development/results/m1';
fs.mkdirSync('build/m1', { recursive: true });
function run(args) {
  try {
    const result = execFileSync(process.execPath, args, { encoding: 'utf8',
      env: { ...process.env, NO_COLOR: '1' }, maxBuffer: 16 * 1024 * 1024 });
    process.stdout.write(result);
    return result;
  } catch (error) {
    process.stdout.write(error.stdout ?? '');
    process.stderr.write(error.stderr ?? '');
    throw error;
  }
}
run(['tools/m1/build.mjs']);
run(['node_modules/vitest/vitest.mjs', 'run', '--config', 'tools/m1/vitest.config.mjs',
  '--reporter=json', '--outputFile=build/m1/dependency-tests.json']);
const tap = run(['--test', '--test-reporter=tap', 'tests/m1/runtime.test.mjs']);
fs.writeFileSync('build/m1/runtime-tests.tap', tap);
run(['tools/m1/demo.mjs']);
// Vitest includes absolute checkout paths. Retain names/results, remove that prefix.
const deps = fs.readFileSync('build/m1/dependency-tests.json', 'utf8');
fs.writeFileSync('build/m1/dependency-tests.json', deps.split(process.cwd() + '/').join(''));
const artifacts = ['hello.bin', 'hello.lst', 'hello.sym', 'hello.hex.txt',
  'hello.listing.json', 'build-report.json', 'demo-result.json', 'runtime-observations.json',
  'runtime-tests.tap', 'dependency-tests.json', 'core-z80.patch'];
fs.mkdirSync(output, { recursive: true });
for (const f of artifacts) fs.copyFileSync('build/m1/' + f, output + '/' + f);
fs.writeFileSync(output + '/manifest.json', JSON.stringify({
  command: 'npm run record:m1', recordedAt: new Date().toISOString(),
  files: Object.fromEntries(artifacts.map(f => [f,
    createHash('sha256').update(fs.readFileSync(output + '/' + f)).digest('hex')]))
}, null, 2) + '\n');
console.log(`M1 evidence saved to ${output}`);
