// Original distribution files are mounted byte-for-byte. The target Config
// comes from Perl's own generator; module parsing and TAP production run on Z80.
import fs from 'node:fs';
import {cases} from './cases.mjs';
import {originalFiles} from './original-files.mjs';
import path from 'node:path';
import {createHash} from 'node:crypto';
import {ExecutionSession} from '../../build/bank/tools.mjs';
import {licensedTestFiles} from './test-media-notices.mjs';
import {formatMedia} from '../m45/media.mjs';
import {checkBankOwnership} from '../shared/bank-inspect.mjs';
import {locateCode} from '../shared/bank-observation.mjs';
const files=originalFiles();
const imagePath=process.env.BANK_IMAGE_PATH??'build/bank/runtime/image.json';
const imageText=fs.readFileSync(imagePath,'utf8');
const metadata=JSON.parse(fs.readFileSync(path.join(path.dirname(imagePath),'runtime.json')));
const caseName=process.env.M59_CASE??'basic';
if(!(caseName in cases))throw Error('Unknown acceptance case: '+caseName);
const code=process.env.M59_SOURCE??cases[caseName];
const output=process.env.M59_RESULT??'build/m59/test-more.json';
const ramPages=Number(process.env.M59_RAM_PAGES??2048),maxTstates=Number(process.env.M59_LIMIT??30000000000);
const a=process.env.M59_RESUME?await ExecutionSession.restore(metadata,imageText,fs.readFileSync(process.env.M59_RESUME,'utf8')):await ExecutionSession.create(metadata,imageText,[{name:'case.pl',bytes:Buffer.from(code)}],{ramPages,storageBytes:formatMedia(licensedTestFiles(files),{bytes:4*1024*1024}),maxTstates});
if(Buffer.from(a.inputs[0].bytes).toString()!==code)throw Error('Resume source differs from requested source');
// The execution budget is a runner setting, not part of Perl's state.
// Preserve the saved budget unless the caller explicitly supplies a new one.
if(process.env.M59_RESUME&&process.env.M59_LIMIT!==undefined){
 if(!Number.isSafeInteger(maxTstates)||maxTstates<=a.machine.cpu.getState().tstates)throw Error('Resume limit must exceed the saved T-state count');
 a.options.maxTstates=maxTstates;a.machine.options.maxTstates=maxTstates;
}
fs.mkdirSync(path.dirname(output),{recursive:true});
const every=Number(process.env.M59_CHECKPOINT_EVERY??1000000000),checkpoint=output+'.checkpoint.json';
if(!Number.isSafeInteger(every)||every<0)throw Error('Invalid checkpoint interval');
const initial=a.machine.cpu.getState().tstates;
let nextCheckpoint=every?(Math.floor(initial/every)+1)*every:Infinity;
a.start();let next=initial+100000000,debugStop=null;

while(a.status==='running'){
 if(process.env.M59_BREAK_RANGE&&a.machine.cpu.getState().tstates>=Number(process.env.M59_BREAK_RANGE)){
  const symbols=a.image.kernel.symbols,label='MM_RANGE',address=symbols[label];
  a.machine.advanceObserved(25000,m=>{const q=m.cpu.getState();return !q.queueDepth&&q.registers.pc===address&&m.memory.locate(address).page===a.image.kernel.symbolPages[label]+(address>=8192?(address>>>12)-2:address>>>12);});
  const q=a.machine.cpu.getState();
  if(!q.queueDepth&&q.registers.pc===address){
   a.pause();const word=p=>a.memory.read(p)|a.memory.read(p+1)<<8;
   debugStop={label,state:q,stack:Array.from({length:24},(_,i)=>{const address=word(q.registers.sp+i*2);return {address,code:locateCode(a.image,a.memory,address)};}),fields:Object.fromEntries(['H32_ID','H32_VECTOR','H32_KEY','H32_INDEX','H32_LENGTH','VC_ID','VC_INDEX','VC_COUNT','BF_ID','BF_POS','BF_COUNT','T59_HV','T59_KEY'].filter(n=>symbols[n]).map(n=>[n,Array.from({length:4},(_,i)=>a.memory.read(symbols[n]+i))]))};
   fs.writeFileSync(output+'.snapshot.json',await a.save());break;
  }
  if(a.machine.done)a.advance();
 }else a.advance();const t=a.machine.cpu.getState().tstates;
 if(t>=next){process.stderr.write('T-state '+t+'\n');next=t+100000000;}
 if(t>=nextCheckpoint&&a.status==='running'){
  a.pause();a.start('boundary');while(a.status==='running')a.advance();
  if(a.status==='paused'){
   fs.writeFileSync(checkpoint+'.tmp',await a.save());fs.renameSync(checkpoint+'.tmp',checkpoint);
   process.stderr.write('Saved instruction boundary '+a.machine.cpu.getState().tstates+'\n');
   nextCheckpoint=(Math.floor(a.machine.cpu.getState().tstates/every)+1)*every;a.start();
  }
 }
}
const r=a.observe(),report={image:metadata.imageSha256,configuration:{ramPages:a.options.ramPages,storageBytes:4*1024*1024,maxTstates:a.options.maxTstates,checkpointEvery:every},capacity:r.capacity,caseName:process.env.M59_SOURCE?null:caseName,code,status:r.status,exitCode:r.exitCode,tstates:r.tstates,stdout:r.stdout,stderr:r.stderr,debugStop,
 ownership:checkBankOwnership(a.memory,a.image.kernel.symbols,{machineRoots:true}).problems,
 files:files.map(f=>({name:f.name,sha256:createHash('sha256').update(f.bytes).digest('hex')}))};
fs.mkdirSync(path.dirname(output),{recursive:true});
fs.writeFileSync(output,JSON.stringify(report,null,2)+'\n');
console.log(JSON.stringify({...report,files:report.files.length},null,2));
