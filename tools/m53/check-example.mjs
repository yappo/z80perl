// Compare unmodified CPAN modules, application modules, and result-file bytes.
// Images, snapshots, full reports and media are generated only under build/.
import fs from 'node:fs';
import path from 'node:path';
import os from 'node:os';
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
import {spawnSync} from 'node:child_process';
import {ExecutionSession} from '../../build/bank/tools.mjs';
import {formatMedia,inspectMedia} from '../m45/media.mjs';
import {checkBankOwnership} from '../shared/bank-inspect.mjs';
import {exampleFiles} from './example-files.mjs';
const code=fs.readFileSync('examples/m53/settings.pl'),files=exampleFiles();
const imageText=fs.readFileSync('build/bank/runtime/image.json','utf8'),metadata=JSON.parse(fs.readFileSync('build/bank/runtime/runtime.json'));
const out='build/m53';fs.mkdirSync(out,{recursive:true});
async function observeReadOnly(saved){
 const c=await ExecutionSession.restore(metadata,imageText,saved),before=c.machine.storage.bytes.slice();
 c.machine.storage.readOnly=true;c.start();while(c.status==='running')c.advance();const z=c.observe();
 return {status:z.status,exitCode:z.exitCode,tstates:z.tstates,stdout:z.stdout,stderr:z.stderr,
  unchanged:Buffer.from(before).equals(Buffer.from(c.machine.storage.bytes)),
  ownership:checkBankOwnership(c.memory,c.image.kernel.symbols,{machineRoots:true}).problems};
}
function checkReadOnly(r){
 // Z80 notification 35 identifies an uncaught die; it is not a Unix status.
 assert.equal(r.status,'abnormal');assert.equal(r.exitCode,35,r.stderr);
 assert.match(r.stderr,/Read-only file system/);assert(r.unchanged);assert.deepEqual(r.ownership,[]);
}
if(process.argv.includes('--read-only')){
 const report=JSON.parse(fs.readFileSync(out+'/integration.json'));
 assert.equal(report.image,metadata.imageSha256,'Use a snapshot/report from this image');
 report.readOnly=await observeReadOnly(fs.readFileSync(out+'/after-first-output.snapshot.json','utf8'));
 fs.writeFileSync(out+'/integration.json',JSON.stringify(report,null,2)+'\n');
 checkReadOnly(report.readOnly);console.log(JSON.stringify(report.readOnly,null,2));process.exit(0);
}
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'z80perl-m53-'));
try{
 for(const f of files){fs.mkdirSync(path.dirname(path.join(dir,f.name)),{recursive:true});fs.writeFileSync(path.join(dir,f.name),f.bytes);}
 fs.writeFileSync(dir+'/settings.pl',code);
 const root=path.resolve('build/m0/reference/perl-5.44.0');
 const p=spawnSync(root+'/perl',['-Ilib','-I'+root+'/lib','settings.pl'],{cwd:dir});assert.equal(p.status,0,p.stderr.toString());
 const a=await ExecutionSession.create(metadata,imageText,[{name:'settings.pl',bytes:code}],{storageBytes:formatMedia(files,{bytes:1048576}),ramPages:512,maxTstates:5000000000});
 let saved=null,next=200000000;
 function progress(session){const t=session.machine.cpu.getState().tstates;if(t>=next){process.stderr.write('T-state '+t+'\n');next+=200000000;}}
 a.start();while(a.status==='running'){
  a.advance();progress(a);
  if(a.status==='running'&&!saved&&a.machine.stdout.length){a.pause();a.start('boundary');while(a.status==='running')a.advance();saved=await a.save();fs.writeFileSync(out+'/after-first-output.snapshot.json',saved);a.start();}
 }
 const r=a.observe(),actualFiles=inspectMedia(a.machine.storage.bytes).files;
 const compareFiles=actualFiles.map(f=>({name:f.name,equal:Buffer.from(f.bytes).equals(fs.readFileSync(path.join(dir,f.name))),bytes:f.bytes.length,sha256:createHash('sha256').update(f.bytes).digest('hex')}));
 const report={image:metadata.imageSha256,abi:metadata.abi,ramPages:512,tstates:r.tstates,status:r.status,exitCode:r.exitCode,stdout:r.stdout,stderr:r.stderr,reference:{status:p.status,stdout:p.stdout.toString(),stderr:p.stderr.toString()},files:compareFiles,ownership:checkBankOwnership(a.memory,a.image.kernel.symbols,{machineRoots:true}).problems,phases:r.phases};
 fs.writeFileSync(out+'/integration.json',JSON.stringify(report,null,2)+'\n');
 assert.equal(r.exitCode,0,r.stderr);assert.deepEqual(Buffer.from(a.machine.stdout),p.stdout);assert.deepEqual(Buffer.from(a.machine.stderr),p.stderr);assert(compareFiles.every(f=>f.equal));assert.deepEqual(report.ownership,[]);assert(saved);
 process.stderr.write('Original-module comparison passed at '+r.tstates+' T-state; checking restore\n');
 fs.writeFileSync(out+'/result.ini',Buffer.from(actualFiles.find(f=>f.name==='result.ini').bytes));
 const b=await ExecutionSession.restore(metadata,imageText,saved);b.start();while(b.status==='running')b.advance();const q=b.observe();
 assert.equal(q.exitCode,r.exitCode);assert.equal(q.tstates,r.tstates);assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());assert.deepEqual(b.machine.storage.bytes,a.machine.storage.bytes);
 report.restore={snapshotTstates:JSON.parse(JSON.parse(saved).data).machine.cpu.tstates,tstates:q.tstates,equal:true,ownership:checkBankOwnership(b.memory,b.image.kernel.symbols,{machineRoots:true}).problems};assert.deepEqual(report.restore.ownership,[]);
 fs.writeFileSync(out+'/integration.json',JSON.stringify(report,null,2)+'\n');
 process.stderr.write('Restore comparison passed; checking read-only storage\n');
 report.readOnly=await observeReadOnly(saved);
 fs.writeFileSync(out+'/integration.json',JSON.stringify(report,null,2)+'\n');
 checkReadOnly(report.readOnly);
 console.log(JSON.stringify(report,null,2));
}finally{fs.rmSync(dir,{recursive:true,force:true});}
