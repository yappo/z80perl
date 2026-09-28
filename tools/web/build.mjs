import { build } from 'esbuild';
import fs from 'node:fs';
import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';

const stage='m20';
if(process.argv.slice(2).some(arg=>arg!=='--m20'))throw Error('The Web console builds only the current runtime');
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
  integrationExample: fs.readFileSync('examples/m21/records.pl','utf8'),
  example: fs.readFileSync('examples/m20/list-operators.pl','utf8') }, null, 2) + '\n');
console.log(`Web console built in build/web (${stage.toUpperCase()} machine code).`);
