import { build } from 'esbuild';
import fs from 'node:fs';
import { createHash } from 'node:crypto';
import { execFileSync } from 'node:child_process';
execFileSync('python3', ['tools/m16/generate_tables.py'], { stdio: 'inherit' });
await build({ entryPoints:['tools/m16/index.mjs'], bundle:true, platform:'node', format:'esm',
  target:'node22', outfile:'build/m16/tools.mjs' });
await build({entryPoints:['web/session.mjs'],bundle:true,platform:'node',format:'esm',target:'node22',outfile:'build/m16/session.mjs'});
const {assembleFile,symbolsOf,writeArtifacts}=await import('../../build/m16/tools.mjs');
const image=assembleFile('runtime/m16.asm'),s=symbolsOf(image);
if(s.M16_LOOP_CODE_START<s.HEAP_END || s.M16_EXTENSION_END>s.CPU_STACK_MIN || s.RUNTIME_END>0x2000 || s.M2_CODE_END>s.HEAP_BASE || s.M16_LOOP_CODE_END>s.SOURCE_BASE) throw Error('M16 region overflow');
writeArtifacts(image,'build/m16/interpreter');
const files=['runtime/m16.asm','runtime/m16-runtime.asm','runtime/m16-base.inc','runtime/m16-abi.inc','runtime/m16-map.inc',
  'runtime/m6-values.inc','runtime/m4-values.inc','runtime/m4-actions.inc','runtime/m5-actions.inc','runtime/m6-actions.inc','runtime/m6-lexer.inc',
  'runtime/m3-abi.inc','runtime/m3-values.inc','runtime/m3-compiler.inc',
  ...fs.readdirSync('runtime/shared').map(f=>'runtime/shared/'+f),
  'grammar/perly-m16.y', ...fs.readdirSync('tools/m16').map(f=>'tools/m16/'+f),
  ...fs.readdirSync('tests/m16').map(f=>'tests/m16/'+f), ...fs.readdirSync('examples/m16').map(f=>'examples/m16/'+f),
  ...fs.readdirSync('tools/shared').map(f=>'tools/shared/'+f),
  'tools/m1/assemble.mjs','tools/m1/machine.mjs','tools/web/build.mjs','tools/web/serve.mjs',
  ...['app.mjs','worker.mjs','session.mjs','index.html','styles.css'].map(f=>'web/'+f),
  'package.json','package-lock.json','reference-perl.json'];
const report={stage:'M16',node:process.version,submodule:execFileSync('git',['-C','z80emuweb','rev-parse','HEAD'],{encoding:'utf8'}).trim(),
  files:Object.fromEntries(files.map(f=>[f,createHash('sha256').update(fs.readFileSync(f)).digest('hex')])),
  binarySha256:createHash('sha256').update(image.binary).digest('hex'),entry:image.entry,
  runtimeBytes:s.RUNTIME_END-s.BOOT,loopCodeBytes:s.M16_LOOP_CODE_END-s.M16_LOOP_CODE_START,extensionBytes:s.M16_EXTENSION_END-s.M16_EXTENSION_START,frontendBytes:s.M2_CODE_END-s.M2_BOOT,
  tableAndActionBytes:s.M14_TABLES_END-0x4000,tableRegionBytes:s.M14_TABLE_REGION_END-0x4000,imageBytes:image.binary.length,diagnostics:image.diagnostics};
fs.writeFileSync('build/m16/build-report.json',JSON.stringify(report,null,2)+'\n');
console.log(`M16 assembled: runtime ${report.runtimeBytes}, frontend ${report.frontendBytes}, tables ${report.tableAndActionBytes} bytes`);
