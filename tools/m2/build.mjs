import { build } from 'esbuild';
import fs from 'node:fs';
import { createHash } from 'node:crypto';
import { execFileSync } from 'node:child_process';

execFileSync('python3', ['tools/m2/generate_tables.py'], { stdio: 'inherit' });
await build({ entryPoints: ['tools/m2/index.mjs'], bundle: true, platform: 'node',
  format: 'esm', target: 'node22', outfile: 'build/m2/tools.mjs' });
const { assembleFile, symbolsOf, writeArtifacts } = await import('../../build/m2/tools.mjs');
const image = assembleFile('runtime/m2.asm'), s = symbolsOf(image);
if (s.M2_CODE_END > 0x5000 || s.M2_TABLES_END > s.SOURCE_BASE) throw new Error('M2 region overflow');
writeArtifacts(image, 'build/m2/interpreter');
const files = ['grammar/perly-m2.y', 'runtime/m1.asm', 'runtime/shared/m1-runtime.inc', 'runtime/abi.inc',
  'runtime/m2.asm', 'runtime/m2-abi.inc', 'tools/m2/generate_tables.py', 'tools/m2/build.mjs',
  'tools/m2/index.mjs', 'tools/m2/source-machine.mjs', 'tools/m1/assemble.mjs',
  'tools/m1/machine.mjs', 'package.json', 'package-lock.json', 'tools/m2/demo.mjs', 'tools/m2/record.mjs',
  'tests/m2/frontend.test.mjs', 'examples/m2/hello.pl', 'reference-perl.json',
  'tools/shared/pin-machine.mjs', 'tools/shared/m2-input.mjs', 'tools/shared/m2-inspect.mjs'];
const report = { stage: 'M2 source lexer/parser/OP generation on Z80', node: process.version,
  submodule: execFileSync('git', ['-C', 'z80emuweb', 'rev-parse', 'HEAD'], { encoding: 'utf8' }).trim(),
  files: Object.fromEntries(files.map(f => [f, createHash('sha256').update(fs.readFileSync(f)).digest('hex')])),
  binarySha256: createHash('sha256').update(image.binary).digest('hex'),
  entry: image.entry, runtimeBytes: s.RUNTIME_END - s.BOOT,
  frontendBytes: s.M2_CODE_END - s.M2_BOOT, tableAndActionBytes: s.M2_TABLES_END - 0x5000,
  imageBytes: image.binary.length, diagnostics: image.diagnostics };
fs.writeFileSync('build/m2/build-report.json', JSON.stringify(report, null, 2) + '\n');
console.log(`M2 assembled: frontend ${report.frontendBytes} bytes, tables/actions ${report.tableAndActionBytes} bytes`);
