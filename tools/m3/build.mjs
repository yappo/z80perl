import { build } from 'esbuild';
import fs from 'node:fs';
import { createHash } from 'node:crypto';
import { execFileSync } from 'node:child_process';
execFileSync('python3', ['tools/m3/generate_tables.py'], { stdio: 'inherit' });
await build({ entryPoints:['tools/m3/index.mjs'], bundle:true, platform:'node', format:'esm',
  target:'node22', outfile:'build/m3/tools.mjs' });
await build({entryPoints:['web/session.mjs'],bundle:true,platform:'node',format:'esm',target:'node22',outfile:'build/m3/session.mjs'});
const {assembleFile,symbolsOf,writeArtifacts}=await import('../../build/m3/tools.mjs');
const image=assembleFile('runtime/m3.asm'),s=symbolsOf(image);
if(s.RUNTIME_END>0x1800 || s.M2_CODE_END>0x5000 || s.M3_TABLES_END>s.SOURCE_BASE) throw Error('M3 region overflow');
writeArtifacts(image,'build/m3/interpreter');
const files=['runtime/m3.asm','runtime/m3-runtime.asm','runtime/m3-base.inc','runtime/m3-abi.inc',
  'runtime/m3-values.inc','runtime/m3-handlers.inc',
  ...fs.readdirSync('runtime/shared').map(f=>'runtime/shared/'+f),'runtime/m3-actions.inc','runtime/m3-compiler.inc','grammar/perly-m3.y',
  'tools/m3/build.mjs','tools/m3/generate_tables.py','tools/m3/index.mjs','tools/m3/source-machine.mjs',
  'tools/shared/m3-input.mjs','tools/shared/m3-inspect.mjs','tools/shared/pin-machine.mjs',
  'tools/shared/m2-input.mjs','tools/shared/m2-inspect.mjs','tools/m1/assemble.mjs','tools/m1/machine.mjs',
  'package.json','package-lock.json','reference-perl.json',
  'tools/m3/demo.mjs','tools/m3/record.mjs','tools/web/build.mjs','tools/web/serve.mjs',
  ...['app.mjs','worker.mjs','session.mjs','index.html','styles.css'].map(f=>'web/'+f),
  ...fs.readdirSync('tests/m3').map(f=>'tests/m3/'+f),...fs.readdirSync('examples/m3').map(f=>'examples/m3/'+f)];
const report={stage:'M3',node:process.version,submodule:execFileSync('git',['-C','z80emuweb','rev-parse','HEAD'],{encoding:'utf8'}).trim(),
  files:Object.fromEntries(files.map(f=>[f,createHash('sha256').update(fs.readFileSync(f)).digest('hex')])),
  binarySha256:createHash('sha256').update(image.binary).digest('hex'),entry:image.entry,
  runtimeBytes:s.RUNTIME_END-s.BOOT,frontendBytes:s.M2_CODE_END-s.M2_BOOT,
  tableAndActionBytes:s.M3_TABLES_END-0x5000,imageBytes:image.binary.length,diagnostics:image.diagnostics};
fs.writeFileSync('build/m3/build-report.json',JSON.stringify(report,null,2)+'\n');
console.log(`M3 assembled: runtime ${report.runtimeBytes}, frontend ${report.frontendBytes}, tables ${report.tableAndActionBytes} bytes`);
