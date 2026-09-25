import { build } from 'esbuild';
import fs from 'node:fs';
import { createHash } from 'node:crypto';
import { execFileSync } from 'node:child_process';

await build({ entryPoints: ['tools/m1/index.mjs'], bundle: true, platform: 'node',
  format: 'esm', target: 'node22', outfile: 'build/m1/tools.mjs' });
const { assembleFile, symbolsOf, writeArtifacts } = await import('../../build/m1/tools.mjs');
const image = assembleFile('examples/m1/hello.asm');
const s = symbolsOf(image);
if (s.RUNTIME_END > 0x5000) throw new Error('Runtime crossed code region');
for (const [label, region] of [['IMAGE_HEADER_START', 'IMAGE_HEADER'], ['HELLO', 'CONST_BASE'],
  ['SV_START', 'SV_BASE'], ['OP_START', 'OP_BASE']]) {
  if (s[label] !== s[region]) throw new Error(`ORG does not match ABI: ${label}`);
}
writeArtifacts(image, 'build/m1/hello');
const patch = execFileSync('git', ['-C', 'z80emuweb', 'diff', '--binary', 'HEAD', '--',
  'packages/core-z80/src/z80-cpu.ts', 'packages/core-z80/tests/z80-cpu.test.ts'], { encoding: 'utf8' });
fs.writeFileSync('build/m1/core-z80.patch', patch);
const files = ['runtime/abi.inc', 'runtime/m1.asm', 'runtime/shared/m1-runtime.inc', 'examples/m1/hello.asm',
  'tools/m1/machine.mjs', 'tools/shared/pin-machine.mjs', 'tools/m1/assemble.mjs', 'tools/m1/index.mjs',
  'tools/m1/build.mjs', 'tools/m1/demo.mjs', 'tools/m1/record.mjs',
  'tools/m1/vitest.config.mjs', 'tests/m1/runtime.test.mjs', 'package.json', 'package-lock.json',
  'z80emuweb/packages/core-z80/src/z80-cpu.ts', 'z80emuweb/packages/core-z80/tests/z80-cpu.test.ts'];
const report = { stage: 'M1 hand-built OPs; no Perl source parser', node: process.version,
  submodule: execFileSync('git', ['-C', 'z80emuweb', 'rev-parse', 'HEAD'], { encoding: 'utf8' }).trim(),
  submodulePatch: 'core-z80.patch',
  submodulePatchSha256: createHash('sha256').update(patch).digest('hex'),
  files: Object.fromEntries(files.map(f => [f, createHash('sha256').update(fs.readFileSync(f)).digest('hex')])),
  binarySha256: createHash('sha256').update(image.binary).digest('hex'),
  origin: image.origin, entry: image.entry, imageBytes: image.binary.length,
  runtimeCodeAndMessagesBytes: s.RUNTIME_END - s.BOOT,
  emittedBytes: image.listing.reduce((n, x) => n + x.bytes.length, 0),
  opBytes: 4 * s.OP_SIZE, svBytes: 3 * s.SV_SIZE, constantBytes: s.CONSTANTS_END - s.CONST_BASE,
  assemblerDiagnostics: image.diagnostics };
fs.writeFileSync('build/m1/build-report.json', JSON.stringify(report, null, 2) + '\n');
console.log(`M1 assembled: runtime ${report.runtimeCodeAndMessagesBytes} bytes; hand-built OPs ${report.opBytes} bytes`);
