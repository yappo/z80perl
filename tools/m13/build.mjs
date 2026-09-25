import { build } from 'esbuild';
import fs from 'node:fs';
import { createHash } from 'node:crypto';
import { execFileSync } from 'node:child_process';
execFileSync('python3', ['tools/m13/generate_tables.py'], { stdio: 'inherit' });
await build({ entryPoints:['tools/m13/index.mjs'], bundle:true, platform:'node', format:'esm',
  target:'node22', outfile:'build/m13/tools.mjs' });
await build({entryPoints:['web/session.mjs'],bundle:true,platform:'node',format:'esm',target:'node22',outfile:'build/m13/session.mjs'});
const {assembleFile,symbolsOf,writeArtifacts}=await import('../../build/m13/tools.mjs');
const image=assembleFile('runtime/m13.asm'),s=symbolsOf(image);
if(s.RUNTIME_END>0x2000 || s.M2_CODE_END>s.HEAP_BASE || s.M13_TABLES_END>s.SOURCE_BASE) throw Error('M13 region overflow');
writeArtifacts(image,'build/m13/interpreter');
const files=['runtime/m13.asm','runtime/m13-runtime.asm','runtime/m13-base.inc','runtime/m13-abi.inc',
  'runtime/m6-values.inc','runtime/m4-values.inc','runtime/m4-actions.inc','runtime/m5-actions.inc','runtime/m6-actions.inc','runtime/m6-lexer.inc',
  'runtime/m3-abi.inc','runtime/m3-values.inc','runtime/m3-compiler.inc',
  ...fs.readdirSync('runtime/shared').map(f=>'runtime/shared/'+f),
  'grammar/perly-m13.y', ...fs.readdirSync('tools/m13').map(f=>'tools/m13/'+f),
  ...fs.readdirSync('tests/m13').map(f=>'tests/m13/'+f), ...fs.readdirSync('examples/m13').map(f=>'examples/m13/'+f),
  ...fs.readdirSync('tools/shared').map(f=>'tools/shared/'+f),
  'tools/m1/assemble.mjs','tools/m1/machine.mjs','tools/web/build.mjs','tools/web/serve.mjs',
  ...['app.mjs','worker.mjs','session.mjs','index.html','styles.css'].map(f=>'web/'+f),
  'package.json','package-lock.json','reference-perl.json'];
const report={stage:'M13',node:process.version,submodule:execFileSync('git',['-C','z80emuweb','rev-parse','HEAD'],{encoding:'utf8'}).trim(),
  files:Object.fromEntries(files.map(f=>[f,createHash('sha256').update(fs.readFileSync(f)).digest('hex')])),
  binarySha256:createHash('sha256').update(image.binary).digest('hex'),entry:image.entry,
  runtimeBytes:s.RUNTIME_END-s.BOOT,frontendBytes:s.M2_CODE_END-s.M2_BOOT,
  tableAndActionBytes:s.M13_TABLES_END-0x5000,imageBytes:image.binary.length,diagnostics:image.diagnostics};
fs.writeFileSync('build/m13/build-report.json',JSON.stringify(report,null,2)+'\n');
console.log(`M13 assembled: runtime ${report.runtimeBytes}, frontend ${report.frontendBytes}, tables ${report.tableAndActionBytes} bytes`);
