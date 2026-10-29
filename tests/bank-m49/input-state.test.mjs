import test from 'node:test';import assert from 'node:assert/strict';import fs from 'node:fs';import os from 'node:os';import path from 'node:path';import{spawnSync}from'node:child_process';
import{ExecutionSession,imageText,metadata,source,run,s}from'../bank-b6/fixture.mjs';import{formatMedia}from'../../tools/m45/media.mjs';import{checkBankOwnership}from'../../tools/shared/bank-inspect.mjs';
const cases=[
 ['input-line','open(my $f,"<","file");my $x=<$f>;warn "message";eval{die "failure"};print $@;close($f);'],
 ['input-chunk','open(my $f,"<","file");local $/="E";my $x=<$f>;warn "message";close($f);'],
 ['input-zero-counter','open(my $f,"<","file");my $x=<$f>;$.=0;warn "message";close($f);'],
 ['input-released','{open(my $f,"<","file");my $x=<$f>;}warn "after";print defined($.)?"D":"U";'],
 ['input-local-line','open(my $f,"<","file");my $x=<$f>;{local $.;open(my $g,"<","file");my $y=<$g>;warn "inner";}warn "outer";close($f);'],
 ['argv-chunk','local $/="E";@ARGV=("file","missing");my @x=<>;warn "message";'],
 ['argv-local','@ARGV=("file");{local *ARGV;@ARGV=("file");print scalar(<>);}print scalar(<>);'],
 ['argv-local-explicit','@ARGV=("file");{local *ARGV;@ARGV=("file");print scalar(<ARGV>);}print scalar(<ARGV>);'],
];
for(const[name,code]of cases)test('M49 '+name,async()=>{const dir=fs.mkdtempSync(path.join(os.tmpdir(),'z80perl-m49-'));try{fs.writeFileSync(path.join(dir,'file'),'ABCDE\nsecond\n');fs.writeFileSync(path.join(dir,'case.pl'),code);const p=spawnSync(path.resolve('build/m0/reference/perl-5.44.0/perl'),['case.pl'],{cwd:dir});assert.equal(p.status,0,String(p.stderr));const a=await ExecutionSession.create(metadata,imageText,[source(code)],{storageBytes:formatMedia([{name:'file',bytes:Buffer.from('ABCDE\nsecond\n')}]),maxTstates:300000000});const r=run(a);assert.equal(r.exitCode,0,JSON.stringify({stdout:r.stdout,stderr:r.stderr,tstates:r.tstates}));assert.equal(r.stdout,String(p.stdout));assert.equal(r.stderr,String(p.stderr));assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);}finally{fs.rmSync(dir,{recursive:true,force:true})}});
