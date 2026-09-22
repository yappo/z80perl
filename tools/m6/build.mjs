import { build } from 'esbuild';
import fs from 'node:fs';
import { createHash } from 'node:crypto';
import { execFileSync } from 'node:child_process';
execFileSync('python3', ['tools/m6/generate_tables.py'], { stdio: 'inherit' });
await build({ entryPoints:['tools/m6/index.mjs'], bundle:true, platform:'node', format:'esm',
  target:'node22', outfile:'build/m6/tools.mjs' });
await build({entryPoints:['web/session.mjs'],bundle:true,platform:'node',format:'esm',target:'node22',outfile:'build/m6/session.mjs'});
const {assembleFile,symbolsOf,writeArtifacts}=await import('../../build/m6/tools.mjs');
const image=assembleFile('runtime/m6.asm'),s=symbolsOf(image);
if(s.RUNTIME_END>0x1800 || s.M2_CODE_END>0x5000 || s.M6_TABLES_END>s.SOURCE_BASE) throw Error('M6 region overflow');
writeArtifacts(image,'build/m6/interpreter');
const files=['runtime/m6.asm','runtime/m6-runtime.asm','runtime/m6-base.inc','runtime/m6-abi.inc',
  'runtime/m6-values.inc','runtime/m4-values.inc','runtime/m4-actions.inc','runtime/m5-actions.inc','runtime/m6-actions.inc','runtime/m6-lexer.inc',
  'runtime/m3-abi.inc','runtime/m3-values.inc','runtime/m3-compiler.inc',
  ...fs.readdirSync('runtime/shared').map(f=>'runtime/shared/'+f),
  'grammar/perly-m6.y', ...fs.readdirSync('tools/m6').map(f=>'tools/m6/'+f),
  ...fs.readdirSync('tests/m6').map(f=>'tests/m6/'+f), ...fs.readdirSync('examples/m6').map(f=>'examples/m6/'+f),
  ...fs.readdirSync('tools/shared').map(f=>'tools/shared/'+f),
  'tools/m1/assemble.mjs','tools/m1/machine.mjs','tools/web/build.mjs','tools/web/serve.mjs',
  ...['app.mjs','worker.mjs','session.mjs','index.html','styles.css'].map(f=>'web/'+f),
  'package.json','package-lock.json','reference-perl.json'];
const report={stage:'M6',node:process.version,submodule:execFileSync('git',['-C','z80emuweb','rev-parse','HEAD'],{encoding:'utf8'}).trim(),
  files:Object.fromEntries(files.map(f=>[f,createHash('sha256').update(fs.readFileSync(f)).digest('hex')])),
  binarySha256:createHash('sha256').update(image.binary).digest('hex'),entry:image.entry,
  runtimeBytes:s.RUNTIME_END-s.BOOT,frontendBytes:s.M2_CODE_END-s.M2_BOOT,
  tableAndActionBytes:s.M6_TABLES_END-0x5000,imageBytes:image.binary.length,diagnostics:image.diagnostics};
fs.writeFileSync('build/m6/build-report.json',JSON.stringify(report,null,2)+'\n');
console.log(`M6 assembled: runtime ${report.runtimeBytes}, frontend ${report.frontendBytes}, tables ${report.tableAndActionBytes} bytes`);
