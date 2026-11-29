import {exampleFiles as configExampleFiles} from '../m53/example-files.mjs';
import {exampleFiles as moduleExampleFiles} from '../m48/example-files.mjs';
import {build} from 'esbuild';
import {prepareProjection} from './deck-media.mjs';
import {preparePreviews} from './deck-previews.mjs';
import {writeLicensePage} from './license-page.mjs';
import fs from 'node:fs';
import {formatMedia} from '../m45/media.mjs';
import {moduleNames} from '../m27/inputs.mjs';
import {spawnSync} from 'node:child_process';
if(process.argv.length>2)throw Error('The standard console builds the current bank runtime; no ABI selection');
const bankBuild = spawnSync(process.execPath, ['tools/bank/build.mjs'], {stdio: 'inherit'});
if (bankBuild.error) throw bankBuild.error;
if (bankBuild.status !== 0) process.exit(bankBuild.status ?? 1);
fs.mkdirSync('build/web',{recursive:true});
const {prepareAccessor} = await import('./deck-snapshot.mjs');
await prepareAccessor();
await prepareProjection();
await preparePreviews();
await build({
  loader:{'.gz':'binary','.html':'text','.css':'text','.pl':'text','.svg':'text'},
  entryPoints:{app:'web/console.mjs',worker:'web/worker.mjs',projection:'web/projection-entry.mjs',
    'projection-worker':'web/projection-worker.mjs',classic:'web/deck.mjs'},
  external:['./classic.js'],
  bundle:true,platform:'browser',format:'esm',target:'es2022',outdir:'build/web',sourcemap:true
});
await build({entryPoints:['web/session.mjs'],bundle:true,platform:'node',format:'esm',target:'node22',outfile:'build/web/session.mjs'});
for(const file of ['index.html','styles.css','projection.html','deck.css','yapc-tokyo-2026-card.png','z80perl-console-card.png'])fs.copyFileSync('web/'+file,'build/web/'+file);
// The public slide URL shares the console's scripts, workers and ROM.
const slideDirectory = 'build/web/yapcjapan2026-slide';
fs.mkdirSync(slideDirectory, {recursive:true});
const slidePage = fs.readFileSync('web/projection.html', 'utf8');
fs.writeFileSync(slideDirectory + '/index.html', slidePage.replace(/(href|src)="\.\//g, '$1="../'));
const bytes=fs.readFileSync('build/bank/runtime/image.json'),image=JSON.parse(bytes);
fs.writeFileSync('build/web/image.json',bytes);
const runtime=JSON.parse(fs.readFileSync('build/bank/runtime/runtime.json','utf8'));
writeLicensePage('build/web',runtime.notices);
fs.writeFileSync('build/web/runtime.json',JSON.stringify({...runtime,
  configExample:{text:fs.readFileSync('examples/m53/settings.pl','utf8'),storage:Buffer.from(formatMedia(configExampleFiles(),{bytes:1048576})).toString('base64')},
  unicodeExample:[['unicode.pl','run'],['lib/utf8.pm','module']].map(([name,kind])=>({name,kind,text:fs.readFileSync('examples/m51/'+name,'utf8')})),
  fileModuleExample:{text:fs.readFileSync('examples/m48/file-modules.pl','utf8'),storage:Buffer.from(formatMedia(moduleExampleFiles(),{bytes:32768})).toString('base64')},
  recordIoExample:{text:fs.readFileSync('examples/m47/records.pl','utf8'),stdin:fs.readFileSync('examples/m47/input.txt').toString('base64'),storage:Buffer.from(formatMedia([],{bytes:16384})).toString('base64')},
  fileIoExample:{text:fs.readFileSync('examples/m46/files.pl','utf8'),storage:Buffer.from(formatMedia([],{bytes:16384})).toString('base64')},
  runtimeExample:fs.readFileSync('examples/m42/runtime.pl','utf8'),warningsExample:[['warnings.pl','run'],['lib/warnings.pm','module']].map(([name,kind])=>({name,kind,text:fs.readFileSync('examples/m41/'+name,'utf8')})),strictExample:[['strict-hints.pl','run'],['lib/strict.pm','module']].map(([name,kind])=>({name,kind,text:fs.readFileSync('examples/m40/'+name,'utf8')})),numericExample:fs.readFileSync('examples/m39/numbers-versions.pl','utf8'),dynamicCodeExample:fs.readFileSync('examples/m38/dynamic-code.pl','utf8'),stringMatchingExample:fs.readFileSync('examples/m37/string-matching.pl','utf8'),regexExample:fs.readFileSync('examples/m36/regular-expressions.pl','utf8'),autoloadDestroyExample:fs.readFileSync('examples/m35/autoload-destroy.pl','utf8'),inheritanceExample:fs.readFileSync('examples/m34/inheritance.pl','utf8'),symbolForwardingExample:fs.readFileSync('examples/m33/symbols-forwarding.pl','utf8'),byteOperationsExample:fs.readFileSync('examples/m32/bytes.pl','utf8'),basicSyntaxExample:fs.readFileSync('examples/m31/basic-syntax.pl','utf8'),diagnosticsExample:fs.readFileSync('examples/m30/diagnostics.pl','utf8'),phaseExample:fs.readFileSync('examples/m29/phases.pl','utf8'),exceptionExample:fs.readFileSync('examples/m28/exceptions.pl','utf8'),example:fs.readFileSync('examples/m20/list-operators.pl','utf8'),integrationExample:fs.readFileSync('examples/m21/records.pl','utf8'),listSyntaxExample:fs.readFileSync('examples/m22/lists.pl','utf8'),packageExample:fs.readFileSync('examples/m23/packages.pl','utf8'),symbolsExample:fs.readFileSync('examples/m24/symbols.pl','utf8'),objectExample:fs.readFileSync('examples/m25/objects.pl','utf8'),accessorExample:[['accessors.pl','run'],...moduleNames.map(name=>['lib/'+name,'module'])].map(([name,kind])=>({name,kind,text:fs.readFileSync('examples/m27/'+name,'utf8')})),moduleExample:[['modules.pl','run'],['lib/Counter.pm','module'],['lib/Answers.pm','module']].map(([name,kind])=>({name,kind,text:fs.readFileSync('examples/m26/'+name,'utf8')}))},null,2)+'\n');
console.log(`Web console built: ABI ${image.abi}, ${image.pages.length} ROM pages`);
