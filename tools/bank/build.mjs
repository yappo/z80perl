import { build } from 'esbuild';
await build({ entryPoints: ['tools/bank/index.mjs'], bundle: true, platform: 'node', format: 'esm', target: 'node22', outfile: 'build/bank/tools.mjs' });
await build({ entryPoints: ['tools/shared/perl-computer.mjs'], bundle: true, platform: 'browser', format: 'esm', target: 'es2022', outfile: 'build/bank/browser-machine.mjs' });
