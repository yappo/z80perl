import { build } from 'esbuild';
import fs from 'node:fs';
import { createHash } from 'node:crypto';
import { execFileSync } from 'node:child_process';
execFileSync('python3', ['tools/m18/generate_tables.py'], { stdio: 'inherit' });
await build({ entryPoints:['tools/m18/index.mjs'], bundle:true, platform:'node', format:'esm',
  target:'node22', outfile:'build/m18/tools.mjs' });
await build({entryPoints:['web/session.mjs'],bundle:true,platform:'node',format:'esm',target:'node22',outfile:'build/m18/session.mjs'});
const {assembleFile,symbolsOf,writeArtifacts}=await import('../../build/m18/tools.mjs');
const image=assembleFile('runtime/m18.asm'),s=symbolsOf(image);
if(s.M18_COMPILE_EXTENSION_END>s.HEAP_END || s.M14_TABLE_REGION_END>s.PAD_SAVE_END || s.M18_LOOP_CODE_START<s.HEAP_END || s.M18_EXTENSION_END>s.CPU_STACK_MIN || s.RUNTIME_END>0x2000 || s.M2_CODE_END>s.HEAP_BASE || s.M18_LOOP_CODE_END>s.SOURCE_BASE) throw Error('M18 region overflow');
writeArtifacts(image,'build/m18/interpreter');
const files=['runtime/m18-table-readers.inc','runtime/m18.asm','runtime/m18-runtime.asm','runtime/m18-base.inc','runtime/m18-abi.inc','runtime/m18-map.inc',
  'runtime/m6-values.inc','runtime/m4-values.inc','runtime/m4-actions.inc','runtime/m5-actions.inc','runtime/m6-actions.inc','runtime/m6-lexer.inc',
  'runtime/m3-abi.inc','runtime/m3-values.inc','runtime/m3-compiler.inc',
  ...fs.readdirSync('runtime/shared').map(f=>'runtime/shared/'+f),
  'grammar/perly-m18.y', ...fs.readdirSync('tools/m18').map(f=>'tools/m18/'+f),
  ...fs.readdirSync('tests/m18').map(f=>'tests/m18/'+f), ...fs.readdirSync('examples/m18').map(f=>'examples/m18/'+f),
  ...fs.readdirSync('tools/shared').map(f=>'tools/shared/'+f),
  'tools/m1/assemble.mjs','tools/m1/machine.mjs','tools/web/build.mjs','tools/web/serve.mjs',
  ...['app.mjs','worker.mjs','session.mjs','index.html','styles.css'].map(f=>'web/'+f),
  'package.json','package-lock.json','reference-perl.json'];
const report={stage:'M18',node:process.version,submodule:execFileSync('git',['-C','z80emuweb','rev-parse','HEAD'],{encoding:'utf8'}).trim(),
  files:Object.fromEntries(files.map(f=>[f,createHash('sha256').update(fs.readFileSync(f)).digest('hex')])),
  binarySha256:createHash('sha256').update(image.binary).digest('hex'),entry:image.entry,
  compileExtensionBytes:s.M18_COMPILE_EXTENSION_END-s.M18_COMPILE_EXTENSION_START,runtimeBytes:s.RUNTIME_END-s.BOOT,loopCodeBytes:s.M18_LOOP_CODE_END-s.M18_LOOP_CODE_START,extensionBytes:s.M18_EXTENSION_END-s.M18_EXTENSION_START,frontendBytes:s.M2_CODE_END-s.M2_BOOT,
  tableAndActionBytes:s.M14_TABLES_END-0xD000,tableRegionBytes:s.M14_TABLE_REGION_END-0xD000,imageBytes:image.binary.length,diagnostics:image.diagnostics};
fs.writeFileSync('build/m18/build-report.json',JSON.stringify(report,null,2)+'\n');
console.log(`M18 assembled: runtime ${report.runtimeBytes}, frontend ${report.frontendBytes}, tables ${report.tableAndActionBytes} bytes`);
