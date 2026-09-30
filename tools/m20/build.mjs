import { build } from 'esbuild';
import fs from 'node:fs';
import { createHash } from 'node:crypto';
import { execFileSync } from 'node:child_process';
execFileSync('python3', ['tools/m20/generate_tables.py'], { stdio: 'inherit' });
await build({ entryPoints:['tools/m20/index.mjs'], bundle:true, platform:'node', format:'esm',
  target:'node22', outfile:'build/m20/tools.mjs' });
await build({entryPoints:['tools/m20/session.mjs'],bundle:true,platform:'node',format:'esm',target:'node22',outfile:'build/m20/session.mjs'});
const {assembleFile,symbolsOf,writeArtifacts}=await import('../../build/m20/tools.mjs');
const image=assembleFile('runtime/m20.asm'),s=symbolsOf(image);
if(s.M20_COMPILE_EXTENSION_END>s.HEAP_END || s.M14_TABLE_REGION_END>s.PAD_SAVE_END || s.M20_LOOP_CODE_START<s.HEAP_END || s.M20_EXTENSION_END>s.CPU_STACK_MIN || s.RUNTIME_END>0x2000 || s.M2_CODE_END>s.HEAP_BASE || s.M20_LOOP_CODE_END>s.SOURCE_BASE) throw Error('M20 region overflow');
writeArtifacts(image,'build/m20/interpreter');
const files=['runtime/m20-table-readers.inc','runtime/m20.asm','runtime/m20-runtime.asm','runtime/m20-base.inc','runtime/m20-abi.inc','runtime/m20-map.inc',
  'runtime/m6-values.inc','runtime/m4-values.inc','runtime/m4-actions.inc','runtime/m5-actions.inc','runtime/m6-actions.inc','runtime/m6-lexer.inc',
  'runtime/m3-abi.inc','runtime/m3-values.inc','runtime/m3-compiler.inc',
  ...fs.readdirSync('runtime/shared').map(f=>'runtime/shared/'+f),
  'grammar/perly-m20.y', ...fs.readdirSync('tools/m20').map(f=>'tools/m20/'+f),
  ...fs.readdirSync('tests/m20').map(f=>'tests/m20/'+f), ...fs.readdirSync('examples/m20').map(f=>'examples/m20/'+f),
  ...fs.readdirSync('tools/shared').map(f=>'tools/shared/'+f),
  'tools/m1/assemble.mjs','tools/m1/machine.mjs','tools/web/build.mjs','tools/web/serve.mjs',
  ...['app.mjs','worker.mjs','session.mjs','index.html','styles.css'].map(f=>'web/'+f),
  'package.json','package-lock.json','reference-perl.json'];
const report={stage:'M20',node:process.version,submodule:execFileSync('git',['-C','z80emuweb','rev-parse','HEAD'],{encoding:'utf8'}).trim(),
  files:Object.fromEntries(files.map(f=>[f,createHash('sha256').update(fs.readFileSync(f)).digest('hex')])),
  binarySha256:createHash('sha256').update(image.binary).digest('hex'),entry:image.entry,
  compileExtensionBytes:s.M20_COMPILE_EXTENSION_END-s.M20_COMPILE_EXTENSION_START,runtimeBytes:s.RUNTIME_END-s.BOOT,loopCodeBytes:s.M20_LOOP_CODE_END-s.M20_LOOP_CODE_START,extensionBytes:s.M20_EXTENSION_END-s.M20_EXTENSION_START,frontendBytes:s.M2_CODE_END-s.M2_BOOT,
  tableBytes:s.M14_TABLES_END-0xD000,actionPointerBytes:JSON.parse(fs.readFileSync("build/m20/parser-report.json")).actionPointerBytes,tableAndActionBytes:s.M14_TABLES_END-0xD000+JSON.parse(fs.readFileSync("build/m20/parser-report.json")).actionPointerBytes,tableRegionBytes:s.M14_TABLE_REGION_END-0xD000,imageBytes:image.binary.length,diagnostics:image.diagnostics};
fs.writeFileSync('build/m20/build-report.json',JSON.stringify(report,null,2)+'\n');
console.log(`M20 assembled: runtime ${report.runtimeBytes}, frontend ${report.frontendBytes}, tables ${report.tableAndActionBytes} bytes`);
