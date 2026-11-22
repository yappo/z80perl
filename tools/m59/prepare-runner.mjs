import fs from 'node:fs';
import path from 'node:path';
import {createHash} from 'node:crypto';
import {ExecutionSession} from '../../build/bank/tools.mjs';
import {licensedTestFiles} from './test-media-notices.mjs';
import {formatMedia} from '../m45/media.mjs';
import {originalFiles} from './original-files.mjs';
import {runnerSource,prepareRunner} from './preloaded-runner.mjs';
import {cases} from './cases.mjs';
import {checkBankOwnership} from '../shared/bank-inspect.mjs';
const imagePath=process.env.BANK_IMAGE_PATH??'build/bank/runtime/image.json';
const imageText=fs.readFileSync(imagePath,'utf8'),metadata=JSON.parse(fs.readFileSync(path.join(path.dirname(imagePath),'runtime.json')));
const output=process.argv[2]??'build/m59/preloaded.snapshot.json';
const inputFiles=[...originalFiles(),...Object.entries(cases).map(([name,code])=>({name:'m59/'+name+'.pl',bytes:Buffer.from(code)}))];
// Extra unchanged distribution files may be listed in a manifest by M60.
if(process.env.PERL_TEST_FILE_MANIFEST)for(const f of JSON.parse(fs.readFileSync(process.env.PERL_TEST_FILE_MANIFEST))){
 const bytes=fs.readFileSync(f.source);
 if(createHash('sha256').update(bytes).digest('hex')!==f.sha256)throw Error('Test fixture hash mismatch: '+f.source);
 if(inputFiles.some(p=>p.name===f.name))throw Error('Duplicate virtual path: '+f.name);
 inputFiles.push({name:f.name,bytes});
}
let files=licensedTestFiles(inputFiles);
const a=process.env.M59_RESUME?await ExecutionSession.restore(metadata,imageText,fs.readFileSync(process.env.M59_RESUME,'utf8')):
 await ExecutionSession.create(metadata,imageText,[{name:'runner.pl',bytes:Buffer.from(runnerSource)}],{ramPages:4096,storageBytes:formatMedia(files,{bytes:4*1024*1024}),maxTstates:60000000000});
if(a.inputs.length!==1||Buffer.from(a.inputs[0].bytes).toString()!==runnerSource)throw Error('Wrong runner source');
// Preparation only reads distribution files. A resumed run must have the
// exact requested medium; do not attribute another fixture set to its state.
const sameMedium = entries => Buffer.from(a.machine.storage.bytes).equals(Buffer.from(formatMedia(entries,{bytes:4*1024*1024})));
if (!sameMedium(files)) {
  if (!process.env.M59_RESUME || !sameMedium(inputFiles)) throw Error('Runner medium differs from requested fixtures');
  const index = files.find(f => f.name === 'licenses/test-media-sources.txt');
  a.metadata.notices = {...metadata.notices, 'test-media-sources.txt': index.bytes.toString()};
  files = inputFiles;
}
let next=a.machine.cpu.getState().tstates+100000000;
fs.mkdirSync(path.dirname(output),{recursive:true});
let saved;
try{
 saved=await prepareRunner(a,{
  onProgress:t=>{if(t>=next){console.error('T-state '+t);next=t+100000000;}},
  onCheckpoint:s=>{
   const latest=output+'.checkpoint.json';
   fs.writeFileSync(output+'.checkpoint.tmp',s);
   // An error during END/DESTROY can be much later than its original cause.
   if(fs.existsSync(latest))fs.renameSync(latest,output+'.previous.json');
   fs.renameSync(output+'.checkpoint.tmp',latest);
  },
 });
}catch(error){
 const r=a.observe();
 fs.writeFileSync(output+'.failed.json',JSON.stringify({image:metadata.imageSha256,source:runnerSource,
  status:r.status,exitCode:r.exitCode,tstates:r.tstates,stdout:r.stdout,stderr:r.stderr,
  ownership:checkBankOwnership(a.memory,a.image.kernel.symbols,{machineRoots:true}).problems,
  error:error.message,files:files.map(f=>({name:f.name,sha256:createHash('sha256').update(f.bytes).digest('hex')}))},null,2)+'\n');
 throw error;
}
fs.writeFileSync(output,saved);
fs.writeFileSync(output+'.manifest.json',JSON.stringify({image:metadata.imageSha256,tstates:a.machine.cpu.getState().tstates,
 source:runnerSource,snapshotSha256:createHash('sha256').update(saved).digest('hex'),
 files:files.map(f=>({name:f.name,sha256:createHash('sha256').update(f.bytes).digest('hex')}))},null,2)+'\n');
console.log('Prepared runner at '+a.machine.cpu.getState().tstates+' T-state');
