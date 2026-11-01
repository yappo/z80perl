// Build an isolated local page; do not change the normal console's server routes.
// By default, preserve the improved baseline host and MessageChannel worker.
// --legacy-timer explicitly reproduces the older scheduler investigation.
import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
import {build} from 'esbuild';

const args=process.argv.slice(2).filter(arg=>arg!=='--legacy-timer');
const base=args[0]??'build/m53-optimization/round5/before';
const legacyTimer=process.argv.includes('--legacy-timer');
const frozen=!legacyTimer;
if(frozen){const m=JSON.parse(fs.readFileSync(path.join(base,'manifest.json')));assert.equal(m.scheduler,'MessageChannel');}
const destination=args[1]??'build/m53-optimization/web-timing';
fs.mkdirSync(destination,{recursive:true});
const sha=text=>createHash('sha256').update(text).digest('hex');
const source=fs.readFileSync('web/worker.mjs','utf8');
const replaceOnce=(text,from,to)=>{
  assert.equal(text.split(from).length,2,'Worker structure changed: '+from);
  return text.replace(from,to);
};
const prefix=source.slice(source.indexOf('let metadata'),source.indexOf('const send='));
assert(prefix.includes('const turns=new MessageChannel();'));
const timerPrefix=`let metadata,imageText,session=null,job=0,timer=null,lastUpdate=0,view={};
const cancel=()=>{clearTimeout(timer);timer=null;};
const schedule=()=>{timer=setTimeout(pump,0);};
`;
for(const variant of ['before','after']){
  const filename=variant==='before'?path.join(base,'runtime/image.json'):'build/bank/runtime/image.json';
  const imageText=fs.readFileSync(filename,'utf8'),image=JSON.parse(imageText);
  fs.writeFileSync(path.join(destination,variant+'-image.json'),imageText);
  fs.writeFileSync(path.join(destination,variant+'-runtime.json'),JSON.stringify({version:1,machine:'perl-computer',abi:image.abi,imageSha256:sha(imageText),perl:'5.44.0'}));
  const oldTimer=variant==='before'&&legacyTimer;
  let s=variant==='before'&&frozen?fs.readFileSync(path.join(base,'web/worker.mjs'),'utf8'):source;
  if(variant==='before'&&frozen)s=replaceOnce(s,"'./session.mjs'",JSON.stringify(path.resolve(base,'web/session.mjs')));
  if(oldTimer)s=replaceOnce(s,prefix,timerPrefix);
  if(oldTimer)s=replaceOnce(s,'function pump(){','function pump(){timer=null;');
  s='let runMs=0,viewMs=0,waitMs=0,scheduledAt=0,turnCount=0;\n'+s;
  s=replaceOnce(s,"function snapshot(){send('snapshot',{result:session.observe(view)});lastUpdate=performance.now();}",
    "function snapshot(){const begin=performance.now();const result=session.observe(view);viewMs+=performance.now()-begin;send('snapshot',{result,timing:{runMs,viewMs,waitMs,turnCount}});lastUpdate=performance.now();}");
  s=replaceOnce(s,'function pump(){','function pump(){turnCount++;if(scheduledAt)waitMs+=performance.now()-scheduledAt;');
  s=replaceOnce(s,'    session.advance();','    const begin=performance.now();session.advance();runMs+=performance.now()-begin;');
  s=oldTimer?replaceOnce(s,'timer=setTimeout(pump,0)','scheduledAt=performance.now();timer=setTimeout(pump,0)'):
    replaceOnce(s,'const schedule=()=>turns.port2.postMessage(++turnToken);','const schedule=()=>{scheduledAt=performance.now();turns.port2.postMessage(++turnToken);};');
  s=replaceOnce(s,"'./runtime.json'",`'./${variant}-runtime.json'`);
  s=replaceOnce(s,"'./image.json'",`'./${variant}-image.json'`);
  await build({stdin:{contents:s,resolveDir:path.resolve('web'),sourcefile:'timed-'+variant+'.mjs'},bundle:true,platform:'browser',format:'esm',target:'es2022',outfile:path.join(destination,variant+'-worker.js')});
}
let html=fs.readFileSync('tools/m53/web-timing.html','utf8');
html=html.replace('MEASUREMENT_DESCRIPTION',legacyTimer?'同じホストコードで、旧タイマー版と現在版を比較します。':'保存した改善済み版と今回の候補版を比較します。両方ともMessageChannelを使います。');
fs.writeFileSync(path.join(destination,'index.html'),html);
console.log(`Timing page: ${destination}/index.html`);
