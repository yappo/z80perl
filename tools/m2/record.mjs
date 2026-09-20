// Save only selected portable evidence, and never overwrite the historical M1 snapshot.
import fs from 'node:fs';
import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';
const output = 'docs/development/results/m2';
fs.mkdirSync('build/m2', { recursive: true });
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
run(['tools/m2/build.mjs']);
run(['node_modules/vitest/vitest.mjs', 'run', '--config', 'tools/m1/vitest.config.mjs',
  '--reporter=json', '--outputFile=build/m2/dependency-tests.json']);
fs.writeFileSync('build/m2/m1-regression-tests.tap', run(['--test', '--test-reporter=tap', 'tests/m1/runtime.test.mjs']));
fs.writeFileSync('build/m2/frontend-tests.tap', run(['--test', '--test-reporter=tap', 'tests/m2/frontend.test.mjs']));
run(['tools/m2/demo.mjs']);
const deps = fs.readFileSync('build/m2/dependency-tests.json', 'utf8');
fs.writeFileSync('build/m2/dependency-tests.json', deps.split(process.cwd() + '/').join(''));
const artifacts = ['interpreter.bin', 'interpreter.lst', 'interpreter.sym', 'interpreter.hex.txt',
  'interpreter.listing.json', 'build-report.json', 'parser-report.json', 'parser-tables.inc',
  'parser-tables.bin', 'parser.output', 'demo-result.json', 'frontend-observations.json',
  'frontend-tests.tap', 'm1-regression-tests.tap', 'dependency-tests.json'];
fs.mkdirSync(output, { recursive: true });
for (const f of artifacts) fs.copyFileSync('build/m2/' + f, output + '/' + f);
fs.writeFileSync(output + '/manifest.json', JSON.stringify({
  command: 'npm run record:m2', recordedAt: new Date().toISOString(),
  note: 'Input file hashes identify uncommitted M2 sources; historical M1 evidence is preserved.',
  files: Object.fromEntries(artifacts.map(f => [f,
    createHash('sha256').update(fs.readFileSync(output + '/' + f)).digest('hex')]))
}, null, 2) + '\n');
console.log(`M2 evidence saved to ${output}`);
