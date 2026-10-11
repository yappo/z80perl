import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import assert from 'node:assert/strict';
import {spawnSync} from 'node:child_process';
import {sourceSnapshot,hash,git} from '../m7/snapshot.mjs';
const root=process.cwd(),directory=process.argv[2]??'build/m27/reproduction';
assert(!fs.existsSync(directory),'Do not overwrite earlier evidence');
const source=sourceSnapshot();source.note='M27 exact executable inputs, including the uncommitted overlay.';
assert.equal(git('-C','z80emuweb','status','--porcelain'),'');
fs.mkdirSync(directory,{recursive:true});
const scratch=fs.mkdtempSync(path.join(os.tmpdir(),'z80-perl-m27-')),checkout=path.join(scratch,'checkout');
const report={passed:false,source,steps:[],checkout,method:'Local Git clones without hardlinks, hashed source overlay, offline npm ci, fixed Perl rebuilt from the verified official archive.'};
const save=()=>fs.writeFileSync(directory+'/report.json',JSON.stringify(report,null,2)+'\n');
function run(label,command,args,cwd=checkout){
 console.log(label);const file=directory+'/'+label+'.log',fd=fs.openSync(file,'wx'),start=Date.now();
 const r=spawnSync(command,args,{cwd,env:{...process.env,NO_COLOR:'1'},stdio:['ignore',fd,fd]});fs.closeSync(fd);
 report.steps.push({label,status:r.status,signal:r.signal,seconds:(Date.now()-start)/1000});save();
 if(r.error||r.status!==0)throw Error(label+': '+(r.error?.message??r.signal??r.status));
}
try{
 run('clone','git',['clone','--local','--no-hardlinks','--no-checkout',root,checkout],root);
 run('checkout','git',['checkout','--detach',source.baseCommit]);
 run('clone-dependency','git',['clone','--local','--no-hardlinks',path.join(root,'z80emuweb'),path.join(checkout,'z80emuweb')]);
 run('checkout-dependency','git',['checkout','--detach',source.submodule],path.join(checkout,'z80emuweb'));
 assert(!fs.existsSync(checkout+'/build'));assert(!fs.existsSync(checkout+'/node_modules'));
 for(const [file,digest] of Object.entries(source.files)){
  assert.equal(hash(file),digest);const dest=path.join(checkout,file);fs.mkdirSync(path.dirname(dest),{recursive:true});fs.copyFileSync(file,dest);
 }
 const lock=JSON.parse(fs.readFileSync('reference-perl.json'));
 const originals=[{file:`build/m0/reference/perl-${lock.version}.tar.gz`,sha256:lock.archive_sha256},{file:'build/m21/reference/Class/Accessor/Lite.pm',sha256:JSON.parse(fs.readFileSync('docs/development/planning/post-m12/cpan-candidates.json')).modules[0].sourceSha256}];
 for(const {file,sha256} of originals){assert.equal(hash(file),sha256);const dest=path.join(checkout,file);fs.mkdirSync(path.dirname(dest),{recursive:true});fs.copyFileSync(file,dest);}
 report.originals=originals;save();
 run('npm-ci','npm',['ci','--offline','--no-audit','--no-fund']);
 run('reference','python3',['tools/m0/build_reference.py','--archive',originals[0].file,'--jobs','2']);
 run('web-build','npm',['run','build:web']);
 run('integration','node',['--test','tests/bank-b6/m27-integration.test.mjs','tests/bank-b5/m27-release.test.mjs']);
 run('original','node',['tools/m27/probe-original.mjs']);
 const artifacts=['bank/runtime/image.json','bank/runtime/runtime.json','bank/runtime/compiler-tables.json','web/app.js','web/worker.js','web/session.mjs','web/runtime.json'];
 report.artifacts=Object.fromEntries(artifacts.map(file=>{const digest=hash('build/'+file);assert.equal(hash(checkout+'/build/'+file),digest,file);return [file,digest];}));
 const a=JSON.parse(fs.readFileSync('build/bank/runtime/image.json')),b=JSON.parse(fs.readFileSync(checkout+'/build/bank/runtime/image.json'));
 assert.deepEqual(a.pages,b.pages);report.identicalRomPages=a.pages.length;
 assert.deepEqual(JSON.parse(fs.readFileSync('build/m27/original-gap.json')),JSON.parse(fs.readFileSync(checkout+'/build/m27/original-gap.json')));
 assert.equal(sourceSnapshot().fingerprint,source.fingerprint,'Executable sources changed during reproduction');
 report.passed=true;report.node=process.version;report.limitations=['Same host and installed toolchain','Source archives were reused after hash validation; downloads were not tested','Focused M27 integration tests, not the entire historical test suite'];
 fs.rmSync(scratch,{recursive:true});report.checkout='<removed temporary checkout>';save();console.log('M27 reproduction passed');
}catch(e){report.error=e.message;save();throw e;}
