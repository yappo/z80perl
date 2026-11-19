// Each run starts from an independently restored Z80 machine. No Perl state
// is synthesized on the host. The reference uses the identical require wrapper.
import fs from 'node:fs';
import path from 'node:path';
import {createHash} from 'node:crypto';
import {spawnSync} from 'node:child_process';
import {ExecutionSession} from '../../build/bank/tools.mjs';
import {restoreForTest,runnerSource} from './preloaded-runner.mjs';
import {inspectMedia} from '../m45/media.mjs';
import {checkBankOwnership} from '../shared/bank-inspect.mjs';
const [snapshotFile,testPath,output]=process.argv.slice(2);
if(!snapshotFile||!testPath||!output)throw Error('Usage: run-prepared.mjs SNAPSHOT TEST_PATH RESULT');
const hash=b=>createHash('sha256').update(b).digest('hex');
const saved=fs.readFileSync(snapshotFile,'utf8'),manifest=JSON.parse(fs.readFileSync(snapshotFile+'.manifest.json'));
const imagePath=process.env.BANK_IMAGE_PATH??'build/bank/runtime/image.json';
const imageText=fs.readFileSync(imagePath,'utf8'),metadata=JSON.parse(fs.readFileSync(path.join(path.dirname(imagePath),'runtime.json')));
if(manifest.image!==metadata.imageSha256||manifest.source!==runnerSource||manifest.snapshotSha256!==hash(saved))throw Error('Prepared runner provenance differs');
const prepared=await restoreForTest(metadata,imageText,saved,testPath),initial=prepared.machine.cpu.getState().tstates;
if(initial!==manifest.tstates)throw Error('Prepared T-state count differs');
const files=inspectMedia(prepared.machine.storage.bytes).files,expected=new Map(manifest.files.map(f=>[f.name,f.sha256]));
if(files.length!==expected.size||files.some(f=>hash(f.bytes)!==expected.get(f.name)))throw Error('Prepared medium differs from its manifest');
const target=files.find(f=>f.name===testPath.replace(/^\.\//,''));if(!target)throw Error('Test source absent from prepared medium');
const a=process.env.M59_RESUME?await ExecutionSession.restore(metadata,imageText,fs.readFileSync(process.env.M59_RESUME,'utf8')):prepared;
if(a.inputs.length!==1||Buffer.from(a.inputs[0].bytes).toString()!==runnerSource||
 !Buffer.from(a.machine.stdin.bytes).equals(Buffer.from(testPath+'\n'))||a.machine.cpu.getState().tstates<initial)throw Error('Resumed machine belongs to another test');
const resumedAt=process.env.M59_RESUME?a.machine.cpu.getState().tstates:null;
fs.mkdirSync(path.dirname(output),{recursive:true});
let next=a.machine.cpu.getState().tstates+100000000,nextCheckpoint=a.machine.cpu.getState().tstates+1000000000;
a.start();
while(a.status==='running'){
 a.advance();const t=a.machine.cpu.getState().tstates;
 if(t>=next){console.error('T-state '+t+'; after preparation '+(t-initial));next=t+100000000;}
 if(t>=nextCheckpoint&&a.status==='running'){
  a.pause();a.start('boundary');while(a.status==='running')a.advance();
  if(a.status==='paused'){fs.writeFileSync(output+'.checkpoint.tmp',await a.save());fs.renameSync(output+'.checkpoint.tmp',output+'.checkpoint.json');nextCheckpoint=t+1000000000;a.start();}
 }
}
const r=a.observe(),actual={status:r.status,exitCode:r.exitCode,stdout:r.stdout,stderr:r.stderr,
 tstates:r.tstates,afterPreparation:r.tstates-initial,capacity:r.capacity,
 ownership:checkBankOwnership(a.memory,a.image.kernel.symbols,{machineRoots:true}).problems};
// A fresh host directory for this result; target-generated Config is excluded.
// The pinned host Perl supplies its own build configuration for reference use.
const cwd=fs.mkdtempSync(path.resolve(output+'.reference-'));
for(const f of files){
 if(['lib/Config.pm','lib/Config_heavy.pl','lib/Config_git.pl'].includes(f.name))continue;
 const dest=path.resolve(cwd,f.name);if(!dest.startsWith(cwd+path.sep))throw Error('Invalid fixture path');
 fs.mkdirSync(path.dirname(dest),{recursive:true});fs.writeFileSync(dest,f.bytes);
}
fs.writeFileSync(path.join(cwd,'runner.pl'),runnerSource);fs.mkdirSync(path.join(cwd,'tmp'),{recursive:true});
const root=path.resolve('build/m0/reference/perl-5.44.0');
const p=spawnSync(path.join(root,'perl'),['-I'+path.join(root,'lib'),'-Ilib','runner.pl'],{
 cwd,input:testPath+'\n',encoding:'utf8',timeout:30000,maxBuffer:8*1024*1024,
 env:{PATH:process.env.PATH,TMPDIR:path.join(cwd,'tmp')},
});
const reference={status:p.status,signal:p.signal,stdout:p.stdout,stderr:p.stderr,error:p.error?.message??null};
const checks={finished:['normal','abnormal'].includes(r.status),referenceFinished:!p.error&&!p.signal&&p.status!==null,
 stdout:r.stdout===p.stdout,stderr:r.stderr===p.stderr,exitCode:r.exitCode===p.status,ownership:actual.ownership.length===0};
let mediaAfter=null,mediaError=null;
try{mediaAfter=inspectMedia(a.machine.storage.bytes).files.map(f=>({name:f.name,bytes:f.bytes.length,sha256:hash(f.bytes)}));}
catch(error){mediaError=error.message;}
checks.mediaValid=mediaError===null;
const report={referenceDirectory:path.relative(process.cwd(),cwd),mediaAfter,mediaError,image:metadata.imageSha256,mode:'independent-prepared-require',preparationTstates:initial,
 snapshotSha256:manifest.snapshotSha256,resumedAt,source:runnerSource,testPath,sourceSha256:hash(target.bytes),
 actual,reference,checks,passed:Object.values(checks).every(Boolean)};
fs.writeFileSync(output,JSON.stringify(report,null,2)+'\n');
console.log(JSON.stringify(report,null,2));if(!report.passed)process.exitCode=1;
