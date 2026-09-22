import { build } from 'esbuild';
import fs from 'node:fs';
import { createHash } from 'node:crypto';
import { execFileSync } from 'node:child_process';
execFileSync('python3', ['tools/m5/generate_tables.py'], { stdio: 'inherit' });
await build({ entryPoints:['tools/m5/index.mjs'], bundle:true, platform:'node', format:'esm',
  target:'node22', outfile:'build/m5/tools.mjs' });
await build({entryPoints:['web/session.mjs'],bundle:true,platform:'node',format:'esm',target:'node22',outfile:'build/m5/session.mjs'});
const {assembleFile,symbolsOf,writeArtifacts}=await import('../../build/m5/tools.mjs');
const image=assembleFile('runtime/m5.asm'),s=symbolsOf(image);
if(s.RUNTIME_END>0x1800 || s.M2_CODE_END>0x5000 || s.M5_TABLES_END>s.SOURCE_BASE) throw Error('M5 region overflow');
writeArtifacts(image,'build/m5/interpreter');
const files=['runtime/m5.asm','runtime/m5-runtime.asm','runtime/m5-base.inc','runtime/m4-abi.inc',
  'runtime/m4-values.inc','runtime/m4-actions.inc','runtime/m5-actions.inc','runtime/m5-lexer.inc',
  'runtime/m3-abi.inc','runtime/m3-values.inc','runtime/m3-compiler.inc',
  ...fs.readdirSync('runtime/shared').map(f=>'runtime/shared/'+f),
  'grammar/perly-m5.y', ...fs.readdirSync('tools/m5').map(f=>'tools/m5/'+f),
  ...fs.readdirSync('tests/m5').map(f=>'tests/m5/'+f), ...fs.readdirSync('examples/m5').map(f=>'examples/m5/'+f),
  ...fs.readdirSync('tools/shared').map(f=>'tools/shared/'+f),
  'tools/m1/assemble.mjs','tools/m1/machine.mjs','tools/web/build.mjs','tools/web/serve.mjs',
  ...['app.mjs','worker.mjs','session.mjs','index.html','styles.css'].map(f=>'web/'+f),
  'package.json','package-lock.json','reference-perl.json'];
const report={stage:'M5',node:process.version,submodule:execFileSync('git',['-C','z80emuweb','rev-parse','HEAD'],{encoding:'utf8'}).trim(),
  files:Object.fromEntries(files.map(f=>[f,createHash('sha256').update(fs.readFileSync(f)).digest('hex')])),
  binarySha256:createHash('sha256').update(image.binary).digest('hex'),entry:image.entry,
  runtimeBytes:s.RUNTIME_END-s.BOOT,frontendBytes:s.M2_CODE_END-s.M2_BOOT,
  tableAndActionBytes:s.M5_TABLES_END-0x5000,imageBytes:image.binary.length,diagnostics:image.diagnostics};
fs.writeFileSync('build/m5/build-report.json',JSON.stringify(report,null,2)+'\n');
console.log(`M5 assembled: runtime ${report.runtimeBytes}, frontend ${report.frontendBytes}, tables ${report.tableAndActionBytes} bytes`);
