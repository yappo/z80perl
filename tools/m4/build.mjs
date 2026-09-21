import { build } from 'esbuild';
import fs from 'node:fs';
import { createHash } from 'node:crypto';
import { execFileSync } from 'node:child_process';
execFileSync('python3', ['tools/m4/generate_tables.py'], { stdio: 'inherit' });
await build({ entryPoints:['tools/m4/index.mjs'], bundle:true, platform:'node', format:'esm',
  target:'node22', outfile:'build/m4/tools.mjs' });
await build({entryPoints:['web/session.mjs'],bundle:true,platform:'node',format:'esm',target:'node22',outfile:'build/m4/session.mjs'});
const {assembleFile,symbolsOf,writeArtifacts}=await import('../../build/m4/tools.mjs');
const image=assembleFile('runtime/m4.asm'),s=symbolsOf(image);
if(s.RUNTIME_END>0x1800 || s.M2_CODE_END>0x5000 || s.M4_TABLES_END>s.SOURCE_BASE) throw Error('M4 region overflow');
writeArtifacts(image,'build/m4/interpreter');
const files=['runtime/m4.asm','runtime/m4-runtime.asm','runtime/m4-base.inc','runtime/m4-abi.inc',
  'runtime/m4-values.inc','runtime/m4-actions.inc','runtime/m4-lexer.inc',
  'runtime/m3-abi.inc','runtime/m3-values.inc','runtime/m3-compiler.inc',
  ...fs.readdirSync('runtime/shared').map(f=>'runtime/shared/'+f),
  'grammar/perly-m4.y', ...fs.readdirSync('tools/m4').map(f=>'tools/m4/'+f),
  ...fs.readdirSync('tests/m4').map(f=>'tests/m4/'+f), ...fs.readdirSync('examples/m4').map(f=>'examples/m4/'+f),
  ...fs.readdirSync('tools/shared').map(f=>'tools/shared/'+f),
  'tools/m1/assemble.mjs','tools/m1/machine.mjs','tools/web/build.mjs','tools/web/serve.mjs',
  ...['app.mjs','worker.mjs','session.mjs','index.html','styles.css'].map(f=>'web/'+f),
  'package.json','package-lock.json','reference-perl.json'];
const report={stage:'M4',node:process.version,submodule:execFileSync('git',['-C','z80emuweb','rev-parse','HEAD'],{encoding:'utf8'}).trim(),
  files:Object.fromEntries(files.map(f=>[f,createHash('sha256').update(fs.readFileSync(f)).digest('hex')])),
  binarySha256:createHash('sha256').update(image.binary).digest('hex'),entry:image.entry,
  runtimeBytes:s.RUNTIME_END-s.BOOT,frontendBytes:s.M2_CODE_END-s.M2_BOOT,
  tableAndActionBytes:s.M4_TABLES_END-0x5000,imageBytes:image.binary.length,diagnostics:image.diagnostics};
fs.writeFileSync('build/m4/build-report.json',JSON.stringify(report,null,2)+'\n');
console.log(`M4 assembled: runtime ${report.runtimeBytes}, frontend ${report.frontendBytes}, tables ${report.tableAndActionBytes} bytes`);
