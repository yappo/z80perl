// Fresh checkout with an explicit, hashed overlay of uncommitted executable inputs.
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import assert from 'node:assert/strict';
import {spawnSync} from 'node:child_process';
import {sourceSnapshot,hash,git} from '../m7/snapshot.mjs';
const phase=process.env.BANK_REPRODUCTION_PHASE??'B7';
if(!['B7','B8'].includes(phase))throw Error('Unknown reproduction phase');
const slug=phase.toLowerCase();
const root=process.cwd(),snapshot=sourceSnapshot();
snapshot.note=`Exact ${phase} executable input overlay; baseCommit alone does not identify uncommitted acceptance tools.`;
assert.equal(snapshot.submodule,'5555ce695c44b7c66ee4031f27ace641b07b0567');
assert.equal(git('-C','z80emuweb','status','--porcelain'),'');
const resume=process.argv[2]==='--resume'?process.argv[3]:null;
const previous=resume?JSON.parse(fs.readFileSync(resume+'/report.json')):null;
const directory=(resume?process.argv[4]:process.argv[2])??`build/bank/${slug}/reproduction`;
if(fs.existsSync(directory))throw Error('Refusing to overwrite reproduction evidence');
fs.mkdirSync(directory,{recursive:true});
const scratch=previous?path.dirname(previous.checkout):fs.mkdtempSync(path.join(os.tmpdir(),`z80-perl-bank-${slug}-`)),checkout=path.join(scratch,'checkout');
function rebuiltReference(report,seen=new Set()){
 if(report.steps.some(s=>s.label==='build-reference'&&s.exitCode===0))return true;
 if(!report.previous)return false;
 const file=path.resolve(report.previous.path,'report.json');
 if(seen.has(file))throw Error('Reproduction history cycle');seen.add(file);
 assert.equal(hash(file),report.previous.reportSha256,'Previous reproduction report changed');
 const ancestor=JSON.parse(fs.readFileSync(file));
 assert.equal(ancestor.checkout,checkout);assert.deepEqual(ancestor.originals,report.originals);assert.deepEqual(ancestor.steps,report.previous.steps);
 return rebuiltReference(ancestor,seen);
}
if(previous){
 if(previous.passed||!previous.error||!rebuiltReference(previous)||previous.checkout!==checkout)throw Error('Expected a completed failed reproduction with rebuilt Perl');
 assert.equal(fs.realpathSync(path.dirname(scratch)),fs.realpathSync(os.tmpdir()));assert.ok(path.basename(scratch).startsWith(`z80-perl-bank-${slug}-`));
 assert.equal(git('-C',checkout,'rev-parse','HEAD'),snapshot.baseCommit);assert.equal(git('-C',checkout+'/z80emuweb','rev-parse','HEAD'),snapshot.submodule);
 for(const [file,digest] of Object.entries(previous.source.files))assert.equal(hash(path.join(checkout,file)),digest,'Fresh input changed outside reproduction: '+file);
}
const steps=[],report={passed:false,method:'Fresh local Git clone without hardlinks; hashed source overlay; offline npm install; fixed Perl rebuilt from verified official source archive.',source:snapshot,checkout,steps,
 workerHostDeadlineMilliseconds:300000,
 previous:resume?{path:resume,reportSha256:hash(resume+'/report.json'),steps:previous.steps}:null};
function save(){fs.writeFileSync(directory+'/report.json',JSON.stringify(report,null,2)+'\n');}
function run(label,command,args,cwd=root){
 console.log('Reproduction: '+label);const log=directory+'/'+String(steps.length+1).padStart(2,'0')+'-'+label+'.log',fd=fs.openSync(log,'wx'),start=Date.now();
 const r=spawnSync(command,args,{cwd,env:{...process.env,NO_COLOR:'1',BANK_WORKER_TEST_DEADLINE_MS:'300000'},stdio:['ignore',fd,fd]});fs.closeSync(fd);
 fs.writeFileSync(log,fs.readFileSync(log,'utf8').replaceAll(checkout,'<fresh-checkout>').replaceAll(root,'<original-checkout>').replaceAll(scratch,'<temporary-directory>'));
 steps.push({label,exitCode:r.status,signal:r.signal,wallSeconds:(Date.now()-start)/1000});save();
 if(r.error||r.status!==0)throw Error(label+' failed: '+(r.error?.message??r.signal??r.status));
}
try{
 if(!previous){
  run('clone','git',['clone','--local','--no-hardlinks','--no-checkout',root,checkout]);
  run('checkout','git',['checkout','--detach',snapshot.baseCommit],checkout);
  run('submodule-clone','git',['clone','--local','--no-hardlinks',path.join(root,'z80emuweb'),path.join(checkout,'z80emuweb')]);
  run('submodule-checkout','git',['checkout','--detach',snapshot.submodule],path.join(checkout,'z80emuweb'));
  assert.equal(fs.existsSync(path.join(checkout,'node_modules')),false);assert.equal(fs.existsSync(path.join(checkout,'build')),false);
 }
 for(const [file,digest] of Object.entries(snapshot.files)){
  assert.equal(hash(file),digest,'Changed source: '+file);const dest=path.join(checkout,file);fs.mkdirSync(path.dirname(dest),{recursive:true});fs.copyFileSync(file,dest);
 }
 const lock=JSON.parse(fs.readFileSync('reference-perl.json'));
 const originals=[{file:`build/m0/reference/perl-${lock.version}.tar.gz`,sha256:lock.archive_sha256},
  {file:'build/m21/reference/Class/Accessor/Lite.pm',sha256:JSON.parse(fs.readFileSync('docs/development/planning/post-m12/cpan-candidates.json')).modules[0].sourceSha256}];
 for(const {file,sha256} of originals){assert.equal(hash(file),sha256);const p=path.join(checkout,file);fs.mkdirSync(path.dirname(p),{recursive:true});fs.copyFileSync(file,p);assert.equal(hash(p),sha256);}
 report.originals=originals;save();
 run('npm-ci','npm',['ci','--offline','--no-audit','--no-fund'],checkout);
 if(!previous)run('build-reference','python3',['tools/m0/build_reference.py','--archive',originals[0].file,'--jobs','2'],checkout);
 else {
  assert.deepEqual(previous.originals,originals);
  report.referenceReuse='The executable rebuilt from the verified archive in the previous attempt of this same fresh checkout; no binary copied from the original checkout.';
 }
 run('all-tests','npm',['test'],checkout);
 const files=['image.json','runtime.json','compiler-tables.json','compiler-table-readers.inc','compiler-actions.inc','resident.bin','resident.sym','resident.lst'];
 const sectionCount=JSON.parse(fs.readFileSync('build/bank/runtime/image.json')).kernel.sections.length;
 for(let i=0;i<sectionCount;i++)for(const ext of ['bin','sym','lst'])files.push(`kernel-${i}.${ext}`);
 const deterministic=files.map(f=>'bank/runtime/'+f).concat(['m20/parser-tables.bin','m20/parser-tables.inc','m20/parser-actions.inc','m20/parser-readers.inc','m20/parser-report.json','m20/parser.output','web/app.js','web/worker.js','web/session.mjs']);
 report.artifacts=Object.fromEntries(deterministic.map(file=>{const a=hash('build/'+file),b=hash(path.join(checkout,'build',file));assert.equal(b,a,'Reproduction mismatch: '+file);return [file,{sha256:a,identical:true}];}));
 const original=JSON.parse(fs.readFileSync('build/bank/runtime/image.json')),fresh=JSON.parse(fs.readFileSync(path.join(checkout,'build/bank/runtime/image.json')));
 assert.deepEqual(fresh.pages,original.pages);report.pages=original.pages.map(p=>({id:p.id,bytesEqual:true}));
 assert.equal(sourceSnapshot().fingerprint,snapshot.fingerprint,'Executable source changed during reproduction');
 report.passed=true;report.node=process.version;report.limitations=['Same host, OS and installed toolchain','Original archives reused after hash validation; download availability not tested','Wall times and temporary absolute paths are not deterministic artifacts'];
 report.checkout='<removed temporary checkout>';save();
 fs.rmSync(scratch,{recursive:true});
 console.log('Fresh checkout acceptance and '+deterministic.length+' artifact hashes passed.');
}catch(e){report.error=e.message;save();throw e;}
