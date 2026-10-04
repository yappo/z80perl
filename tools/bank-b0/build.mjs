import { build } from 'esbuild';
await build({ entryPoints: ['tools/bank-b0/index.mjs'], bundle: true, platform: 'node',
  format: 'esm', target: 'node22', outfile: 'build/bank-b0/tools.mjs' });
