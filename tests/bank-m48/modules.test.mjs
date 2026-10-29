import test from 'node:test';import assert from 'node:assert/strict';import fs from 'node:fs';import os from 'node:os';import path from 'node:path';import {spawnSync}from'node:child_process';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {formatMedia,inspectMedia} from '../../tools/m45/media.mjs';import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const perl=path.resolve('build/m0/reference/perl-5.44.0/perl');
const cases=[
 ['require','require A;print A::value(),":",$INC{"A.pm"};',{'lib/A.pm':'package A;sub value{17}1;'}],
 ['nested-use','use A ();print A::value(),":",$INC{"B.pm"};',{'lib/A.pm':'package A;use B ();sub value{B::value()+2}1;','lib/B.pm':'package B;sub value{5}1;'}],
 ['search-order','@INC=("first","lib");require A;print A::value(),":",$INC{"A.pm"};',{'lib/A.pm':'package A;sub value{1}1;','first/A.pm':'package A;sub value{2}1;'}],
 ['direct','my $r=require "./A.pm";print $r,":",A::value(),":",$INC{"./A.pm"};',{'A.pm':'package A;sub value{3}7;'}],
 ['false-retry','for(1..2){eval{require A};print $@,exists($INC{"A.pm"})?"D":"U";}',{'lib/A.pm':'0;'}],
 ['die-retry','for(1..2){eval{require A};print $@,defined($INC{"A.pm"})?"D":"U";}',{'lib/A.pm':'die "failed\\n";'}],
 ['closure','require A;my $c=A::make();delete $INC{"A.pm"};require A;print $c->(),":",$c->();',{'lib/A.pm':'package A;sub make{my $n=4;sub{++$n}}1;'}],
 ['rewrite','require A;open(my $f,">","lib/A.pm");print $f "package A;sub value{8}1;";close($f);delete $INC{"A.pm"};require A;print A::value();',{'lib/A.pm':'package A;sub value{3}1;'}],
];
for(const[name,code,files]of cases)test('M48 virtual module '+name,async()=>{const dir=fs.mkdtempSync(path.join(os.tmpdir(),'z80perl-m48-'));try{for(const[n,data]of Object.entries(files)){fs.mkdirSync(path.dirname(path.join(dir,n)),{recursive:true});fs.writeFileSync(path.join(dir,n),data);}fs.writeFileSync(path.join(dir,'case.pl'),code);const p=spawnSync(perl,['-Ilib','case.pl'],{cwd:dir});assert.equal(p.status,0,p.stderr.toString());const a=await ExecutionSession.create(metadata,imageText,[source(code)],{storageBytes:formatMedia(Object.entries(files).map(([name,text])=>({name,bytes:Buffer.from(text)}))),maxTstates:500000000});const r=run(a);assert.equal(r.status,'normal',JSON.stringify({stderr:r.stderr,exit:r.exitCode,stdout:r.stdout,tstates:r.tstates}));assert.equal(r.stdout,p.stdout.toString());assert.equal(r.stderr,p.stderr.toString());assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);for(const f of inspectMedia(a.machine.storage.bytes).files)assert.deepEqual(Buffer.from(f.bytes),fs.readFileSync(path.join(dir,f.name)));}finally{fs.rmSync(dir,{recursive:true,force:true});}});
