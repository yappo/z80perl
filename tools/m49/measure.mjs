import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
import {pathToFileURL} from 'node:url';
import {spawnSync} from 'node:child_process';
import {formatMedia,inspectMedia} from '../m45/media.mjs';
import {exampleFiles} from '../m48/example-files.mjs';
const [imagePath='build/bank/runtime/image.json',runtimePath='build/bank/tools.mjs']=process.argv.slice(2);
const {ExecutionSession}=await import(pathToFileURL(path.resolve(runtimePath)));
const imageText=fs.readFileSync(imagePath,'utf8'),image=JSON.parse(imageText);
const metadata={version:1,machine:'perl-computer',abi:image.abi,imageSha256:createHash('sha256').update(imageText).digest('hex'),perl:'5.44.0'};
const cases=[
 {name:'constant',code:'print 1;'},
 {name:'arithmetic',code:'my $n=0;for(1..30){$n += $_*3}print $n;'},
 {name:'hash',code:'my %h;for(1..20){$h{"key".$_}=$_}my $n=0;for(1..20){$n += $h{"key".$_}}print $n;'},
 {name:'methods',code:'package A;sub value{7}package B;our @ISA=("A");package main;my $o=bless {},"B";for(1..3){print $o->value()}'},
 {name:'records',code:fs.readFileSync('examples/m47/records.pl','utf8'),stdin:fs.readFileSync('examples/m47/input.txt')},
 {name:'file-modules',code:fs.readFileSync('examples/m48/file-modules.pl','utf8'),files:exampleFiles()},
];
const results=[];
for(const c of cases){
 const dir=fs.mkdtempSync(path.join(os.tmpdir(),'z80perl-m49-measure-'));
 try{
  for(const f of c.files??[]){fs.mkdirSync(path.dirname(path.join(dir,f.name)),{recursive:true});fs.writeFileSync(path.join(dir,f.name),f.bytes);}
  fs.writeFileSync(path.join(dir,'case.pl'),c.code);
  const ref=spawnSync(path.resolve('build/m0/reference/perl-5.44.0/perl'),['-Ilib','case.pl'],{cwd:dir,input:c.stdin});assert.equal(ref.status,0,String(ref.stderr));
  const a=await ExecutionSession.create(metadata,imageText,[{name:'case.pl',bytes:Buffer.from(c.code)}],{storageBytes:formatMedia(c.files??[],{bytes:32768}),stdinBytes:c.stdin??new Uint8Array(),maxTstates:800000000});
  a.start();while(a.status==='running')a.advance();const r=a.observe();assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,String(ref.stdout));assert.equal(r.stderr,String(ref.stderr));
  for(const f of inspectMedia(a.machine.storage.bytes).files)assert.deepEqual(Buffer.from(f.bytes),fs.readFileSync(path.join(dir,f.name)));
  // These inputs load modules during use, and do not compile new code in
  // their main body. The final phase 2 is therefore the outer compilation.
  // Time before it includes BEGIN/use execution, not just parser work.
  const start=r.phases.find(p=>p.phase===1)?.tstates,parsed=r.phases.findLast(p=>p.phase===2)?.tstates;
  const body=r.phases.find(p=>p.phase===3&&p.tstates>=parsed)?.tstates,ended=r.phases.find(p=>p.phase===4&&p.tstates>body)?.tstates;
  results.push({name:c.name,image:metadata.imageSha256,tstates:r.tstates,parseStart:start,parsed,bodyStart:body,bodyEnd:ended,compileAndUse:parsed-start,body:ended-body,end:r.tstates-ended,stdout:r.stdout,stderr:r.stderr,phases:r.phases});
  process.stderr.write(c.name+' '+r.tstates+'\n');
 }finally{fs.rmSync(dir,{recursive:true,force:true});}
}
console.log(JSON.stringify(results,null,2));
