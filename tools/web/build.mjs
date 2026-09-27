import { build } from 'esbuild';
import fs from 'node:fs';
import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';

const stage = process.argv.includes('--m20') ? 'm20' : process.argv.includes('--m19') ? 'm19' : process.argv.includes('--m18') ? 'm18' : process.argv.includes('--m17') ? 'm17' : process.argv.includes('--m16') ? 'm16' : process.argv.includes('--m15') ? 'm15' : process.argv.includes('--m14') ? 'm14' : process.argv.includes('--m13') ? 'm13' : process.argv.includes('--m12') ? 'm12' : process.argv.includes('--m11') ? 'm11' : process.argv.includes('--m10') ? 'm10' : process.argv.includes('--m9') ? 'm9' : process.argv.includes('--m8') ? 'm8' : process.argv.includes('--m6') ? 'm6' : process.argv.includes('--m5') ? 'm5' : process.argv.includes('--m4') ? 'm4' : process.argv.includes('--m3') ? 'm3' : process.argv.includes('--m2') ? 'm2' : 'm20';
execFileSync(process.execPath, [`tools/${stage}/build.mjs`], { stdio: 'inherit' });
const { assembleFile, symbolsOf } = await import(`../../build/${stage}/tools.mjs`);
const image = assembleFile(`runtime/${stage}.asm`);
fs.mkdirSync('build/web', { recursive: true });
await build({ entryPoints: { app: 'web/app.mjs', worker: 'web/worker.mjs' }, bundle: true,
  platform: 'browser', format: 'esm', target: 'es2022', outdir: 'build/web', sourcemap: true });
await build({ entryPoints: ['web/session.mjs'], bundle: true, platform: 'node', format: 'esm',
  target: 'node22', outfile: 'build/web/session.mjs' });
for (const file of ['index.html', 'styles.css']) fs.copyFileSync('web/' + file, 'build/web/' + file);
fs.writeFileSync('build/web/interpreter.bin', image.binary);
fs.writeFileSync('build/web/runtime.json', JSON.stringify({ origin: image.origin, entry: image.entry,
  stage: stage.toUpperCase(), symbols: symbolsOf(image), perl: JSON.parse(fs.readFileSync('reference-perl.json')).version,
  binarySha256: createHash('sha256').update(image.binary).digest('hex'),
  integrationExample: stage === 'm20' ? fs.readFileSync('examples/m21/records.pl', 'utf8') : undefined,
  example: fs.readFileSync(stage === 'm20' ? 'examples/m20/list-operators.pl' : stage === 'm19' ? 'examples/m19/string-builtins.pl' : stage === 'm18' ? 'examples/m18/references.pl' : stage === 'm17' ? 'examples/m17/hashes.pl' : stage === 'm16' ? 'examples/m16/loops.pl' : stage === 'm15' ? 'examples/m15/arguments.pl' : stage === 'm14' ? 'examples/m14/arrays.pl' : stage === 'm13' ? 'examples/m13/expressions.pl' : stage === 'm12' ? 'examples/m12/counters.pl' : stage === 'm11' ? 'examples/m11/subroutines.pl' : stage === 'm10' ? 'examples/m10/strings.pl' : stage === 'm9' ? 'examples/m9/fibonacci.pl' : stage === 'm8' ? 'examples/m8/fibonacci.pl' : stage === 'm6' ? 'examples/m6/diagnostics.pl' : stage === 'm5' ? 'examples/m5/loops.pl' : stage === 'm4' ? 'examples/m4/branches.pl' : stage === 'm3' ? 'examples/m3/variables.pl' : 'examples/m2/hello.pl', 'utf8') }, null, 2) + '\n');
console.log(`Web console built in build/web (${stage.toUpperCase()} machine code).`);
