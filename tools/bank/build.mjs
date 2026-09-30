import { build } from 'esbuild';
await build({ entryPoints: ['tools/bank/index.mjs'], bundle: true, platform: 'node', format: 'esm', target: 'node22', outfile: 'build/bank/tools.mjs' });
await build({ entryPoints: ['tools/shared/perl-computer.mjs'], bundle: true, platform: 'browser', format: 'esm', target: 'es2022', outfile: 'build/bank/browser-machine.mjs' });
// Bison generation is a build-time operation; Perl parsing stays on the Z80.
const {execFileSync}=await import('node:child_process');
execFileSync('python3',['tools/m20/generate_tables.py'],{stdio:'inherit'});
const {linkResident}=await import('./link-resident.mjs');
const {linkKernel}=await import('./link-kernel.mjs');
const resident=linkResident();
const image=linkKernel(resident);
const boot=linkResident('build/bank/runtime',{page:image.kernel.symbolPages.MACHINE32_BOOT,address:image.kernel.symbols.MACHINE32_BOOT});
if(boot.symbols.BANK_CALL!==image.symbols.BANK_CALL)throw Error('Resident gateway moved after linking');
image.pages.splice(0,2,...boot.pages);
image.symbols=boot.symbols;
const fs=await import('node:fs');
const imageText=JSON.stringify(image)+'\n';
fs.writeFileSync('build/bank/runtime/image.json',imageText);
const {createHash}=await import('node:crypto');
fs.writeFileSync('build/bank/runtime/runtime.json',JSON.stringify({version:1,machine:'perl-computer',abi:image.abi,
  imageSha256:createHash('sha256').update(imageText).digest('hex'),
  perl:JSON.parse(fs.readFileSync('reference-perl.json')).version},null,2)+'\n');
console.log(`Bank image: ${image.pages.length} physical ROM pages; resident ${image.placements[0].bytes} bytes`);
