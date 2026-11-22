import { build } from 'esbuild';
import {distributionNotices, writeNotices} from '../shared/distribution-notices.mjs';
import { checkReferencePerl } from '../m50/properties.mjs';
try {
  checkReferencePerl();
} catch (error) {
  console.error(error.message);
  process.exit(1);
}
await build({ entryPoints: ['tools/bank/index.mjs'], bundle: true, platform: 'node', format: 'esm', target: 'node22', outfile: 'build/bank/tools.mjs' });
await build({ entryPoints: ['tools/shared/perl-computer.mjs'], bundle: true, platform: 'browser', format: 'esm', target: 'es2022', outfile: 'build/bank/browser-machine.mjs' });
// Bison generation is a build-time operation; Perl parsing stays on the Z80.
const {execFileSync}=await import('node:child_process');
execFileSync(process.execPath,['tools/bank/generate-perl-sort.mjs'],{stdio:'inherit'});
execFileSync('python3',['tools/m20/generate_tables.py'],{stdio:'inherit',env:{...process.env,PERL_GRAMMAR:'grammar/perly-m59.y',PERL_PARSER_OUTPUT:'build/bank/parser'}});
const {linkResident}=await import('./link-resident.mjs');
const {linkKernel}=await import('./link-kernel.mjs');
const output=process.env.BANK_BUILD_DIRECTORY??'build/bank/runtime';
const resident=linkResident(output);
const sourceDirectory=process.env.BANK_SOURCE_DIRECTORY??'runtime/bank';
const image=linkKernel(resident,output,{sourceDirectory});
image.romPages=Math.max(64,...image.placements.map(p=>p.firstPage+(p.pageCount??2)-0x8000));
const boot=linkResident(output,{page:image.kernel.symbolPages.MACHINE32_BOOT,address:image.kernel.symbols.MACHINE32_BOOT},image.romPages);
if(boot.symbols.BANK_CALL!==image.symbols.BANK_CALL)throw Error('Resident gateway moved after linking');
// Keep the linked memory helpers in the permanently mapped ROM pair.
// Relinking reset/gateway bytes changes only the range before kernel section 0.
const residentStart=image.kernel.sections[0].codeOrigin;
if(boot.placements[0].bytes>residentStart)throw Error('Resident gateway overlaps memory kernel');
for(let address=residentStart;address<8192;address++){
  const page=address>>>12,offset=address&4095;
  boot.pages[page].bytes[offset]=image.pages[page].bytes[offset];
}
image.pages.splice(0,2,...boot.pages);
image.symbols=boot.symbols;
const fs=await import('node:fs');
const {loadBankImage}=await import('../shared/bank-image.mjs');
loadBankImage(image); // Reject invalid physical placement before publishing an image.
const imageText=JSON.stringify(image)+'\n';
fs.writeFileSync(output+'/image.json',imageText);
const {createHash}=await import('node:crypto');
const notices=distributionNotices(sourceDirectory);
writeNotices(output+'/licenses',notices);
fs.writeFileSync(output+'/runtime.json',JSON.stringify({version:1,machine:'perl-computer',abi:image.abi,
  imageSha256:createHash('sha256').update(imageText).digest('hex'),
  notices,perl:JSON.parse(fs.readFileSync('reference-perl.json')).version},null,2)+'\n');
console.log(`Bank image: ${image.pages.length} physical ROM pages; resident ${image.placements[0].bytes} bytes`);
