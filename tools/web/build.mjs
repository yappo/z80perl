import { build } from 'esbuild';
import fs from 'node:fs';
import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';

execFileSync(process.execPath, ['tools/m2/build.mjs'], { stdio: 'inherit' });
const { assembleFile, symbolsOf } = await import('../../build/m2/tools.mjs');
const image = assembleFile('runtime/m2.asm');
fs.mkdirSync('build/web', { recursive: true });
await build({ entryPoints: { app: 'web/app.mjs', worker: 'web/worker.mjs' }, bundle: true,
  platform: 'browser', format: 'esm', target: 'es2022', outdir: 'build/web', sourcemap: true });
await build({ entryPoints: ['web/session.mjs'], bundle: true, platform: 'node', format: 'esm',
  target: 'node22', outfile: 'build/web/session.mjs' });
for (const file of ['index.html', 'styles.css']) fs.copyFileSync('web/' + file, 'build/web/' + file);
fs.writeFileSync('build/web/interpreter.bin', image.binary);
fs.writeFileSync('build/web/runtime.json', JSON.stringify({ origin: image.origin, entry: image.entry,
  symbols: symbolsOf(image), perl: JSON.parse(fs.readFileSync('reference-perl.json')).version,
  binarySha256: createHash('sha256').update(image.binary).digest('hex'),
  example: fs.readFileSync('examples/m2/hello.pl', 'utf8') }, null, 2) + '\n');
console.log('Web console built in build/web (the same M2 machine code).');
