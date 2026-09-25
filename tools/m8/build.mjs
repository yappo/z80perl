import { build } from 'esbuild';
import fs from 'node:fs';
import { createHash } from 'node:crypto';
import { execFileSync } from 'node:child_process';
execFileSync('python3', ['tools/m8/generate_tables.py'], { stdio: 'inherit' });
await build({ entryPoints:['tools/m8/index.mjs'], bundle:true, platform:'node', format:'esm',
  target:'node22', outfile:'build/m8/tools.mjs' });
await build({entryPoints:['web/session.mjs'],bundle:true,platform:'node',format:'esm',target:'node22',outfile:'build/m8/session.mjs'});
const {assembleFile,symbolsOf,writeArtifacts}=await import('../../build/m8/tools.mjs');
const image=assembleFile('runtime/m8.asm'),s=symbolsOf(image);
if(s.RUNTIME_END>0x1800 || s.M2_CODE_END>0x5000 || s.M8_TABLES_END>s.SOURCE_BASE) throw Error('M8 region overflow');
writeArtifacts(image,'build/m8/interpreter');
const files=['runtime/m8.asm','runtime/m8-runtime.asm','runtime/m8-base.inc','runtime/m6-abi.inc',
  'runtime/m6-values.inc','runtime/m4-values.inc','runtime/m4-actions.inc','runtime/m5-actions.inc','runtime/m6-actions.inc','runtime/m6-lexer.inc',
  'runtime/m3-abi.inc','runtime/m3-values.inc','runtime/m3-compiler.inc',
  ...fs.readdirSync('runtime/shared').map(f=>'runtime/shared/'+f),
  'grammar/perly-m8.y', ...fs.readdirSync('tools/m8').map(f=>'tools/m8/'+f),
  ...fs.readdirSync('tests/m8').map(f=>'tests/m8/'+f), ...fs.readdirSync('examples/m8').map(f=>'examples/m8/'+f),
  ...fs.readdirSync('tools/shared').map(f=>'tools/shared/'+f),
  'tools/m1/assemble.mjs','tools/m1/machine.mjs','tools/web/build.mjs','tools/web/serve.mjs',
  ...['app.mjs','worker.mjs','session.mjs','index.html','styles.css'].map(f=>'web/'+f),
  'package.json','package-lock.json','reference-perl.json'];
const report={stage:'M8',node:process.version,submodule:execFileSync('git',['-C','z80emuweb','rev-parse','HEAD'],{encoding:'utf8'}).trim(),
  files:Object.fromEntries(files.map(f=>[f,createHash('sha256').update(fs.readFileSync(f)).digest('hex')])),
  binarySha256:createHash('sha256').update(image.binary).digest('hex'),entry:image.entry,
  runtimeBytes:s.RUNTIME_END-s.BOOT,frontendBytes:s.M2_CODE_END-s.M2_BOOT,
  tableAndActionBytes:s.M8_TABLES_END-0x5000,imageBytes:image.binary.length,diagnostics:image.diagnostics};
fs.writeFileSync('build/m8/build-report.json',JSON.stringify(report,null,2)+'\n');
console.log(`M8 assembled: runtime ${report.runtimeBytes}, frontend ${report.frontendBytes}, tables ${report.tableAndActionBytes} bytes`);
