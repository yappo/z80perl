import fs from 'node:fs';
import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';
const out = 'docs/development/results/web-console';
const hash = file => createHash('sha256').update(fs.readFileSync(file)).digest('hex');
function run(args) {
  try { const output = execFileSync(process.execPath, args, { encoding: 'utf8', env: { ...process.env, NO_COLOR: '1' }, maxBuffer: 16 * 1024 * 1024 }); process.stdout.write(output); return output; }
  catch (error) { process.stdout.write(error.stdout ?? ''); process.stderr.write(error.stderr ?? ''); throw error; }
}
run(['tools/m1/build.mjs']); run(['tools/web/build.mjs']);
run(['node_modules/vitest/vitest.mjs', 'run', '--config', 'tools/m1/vitest.config.mjs', '--reporter=json', '--outputFile=build/web/dependency-tests.json']);
for (const [name, file] of [['m1-tests.tap', 'tests/m1/runtime.test.mjs'], ['m2-tests.tap', 'tests/m2/frontend.test.mjs'], ['web-tests.tap', 'tests/web/session.test.mjs']]) {
  fs.writeFileSync('build/web/' + name, run(['--test', '--test-reporter=tap', file]));
}
const deps = fs.readFileSync('build/web/dependency-tests.json', 'utf8');
fs.writeFileSync('build/web/dependency-tests.json', deps.split(process.cwd() + '/').join(''));
const inputs = ['package.json', 'package-lock.json', 'tools/m1/machine.mjs', 'tools/m1/build.mjs', 'tools/m2/build.mjs', 'tools/m2/source-machine.mjs',
  ...['pin-machine.mjs', 'm2-input.mjs', 'm2-inspect.mjs'].map(f => 'tools/shared/' + f),
  ...['index.html', 'styles.css', 'app.mjs', 'worker.mjs', 'session.mjs'].map(f => 'web/' + f),
  ...['build.mjs', 'serve.mjs', 'record.mjs'].map(f => 'tools/web/' + f), 'tests/web/session.test.mjs'];
fs.writeFileSync('build/web/build-report.json', JSON.stringify({ command: 'npm run record:web', recordedAt: new Date().toISOString(), node: process.version,
  submodule: execFileSync('git', ['-C', 'z80emuweb', 'rev-parse', 'HEAD'], { encoding: 'utf8' }).trim(),
  files: Object.fromEntries(inputs.map(f => [f, hash(f)])),
  bundles: Object.fromEntries(['app.js','worker.js','interpreter.bin'].map(f => [f, { bytes: fs.statSync('build/web/' + f).size, sha256: hash('build/web/' + f) }])),
  note: 'Automated session tests run under Node; browser UI observations are documented separately. M1/M2 historical evidence is preserved.'
}, null, 2) + '\n');
const artifacts = ['build-report.json','session-observations.json','dependency-tests.json','m1-tests.tap','m2-tests.tap','web-tests.tap'];
fs.mkdirSync(out, { recursive: true });
for (const f of artifacts) fs.copyFileSync('build/web/' + f, out + '/' + f);
fs.writeFileSync(out + '/manifest.json', JSON.stringify({ files: Object.fromEntries(artifacts.map(f => [f, hash(out + '/' + f)])) }, null, 2) + '\n');
console.log('Web console evidence saved; historical M1/M2 snapshots unchanged.');
