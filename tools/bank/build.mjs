import { build } from 'esbuild';
await build({ entryPoints: ['tools/bank/index.mjs'], bundle: true, platform: 'node', format: 'esm', target: 'node22', outfile: 'build/bank/tools.mjs' });
await build({ entryPoints: ['tools/shared/perl-computer.mjs'], bundle: true, platform: 'browser', format: 'esm', target: 'es2022', outfile: 'build/bank/browser-machine.mjs' });
// Bison generation is a build-time operation; Perl parsing stays on the Z80.
const {execFileSync}=await import('node:child_process');
execFileSync('python3',['tools/m20/generate_tables.py'],{stdio:'inherit'});
const {linkRuntime}=await import('./link-runtime.mjs');
const {linkKernel}=await import('./link-kernel.mjs');
const image=linkKernel(linkRuntime());
console.log(`Bank image: ${image.pages.length} physical ROM pages; resident ${image.placements[0].bytes} bytes`);
