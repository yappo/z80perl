import test from 'node:test';import assert from 'node:assert/strict';import fs from 'node:fs';import os from 'node:os';import path from 'node:path';import{spawnSync}from'node:child_process';
import{ExecutionSession,imageText,metadata,source,run,s}from'../bank-b6/fixture.mjs';import{formatMedia}from'../../tools/m45/media.mjs';import{checkBankOwnership}from'../../tools/shared/bank-inspect.mjs';
const cases=[
 ['scope','$^W=1;{open(my $f,">","file");read($f,my $s,1);}print "done";'],
 ['default','{open(my $f,">","file");read($f,my $s,1);}print "done";'],
 ['global','$^W=1;open(my $f,">","file");read($f,my $s,1);print "done";'],
 ['hook','$^W=1;$SIG{__WARN__}=sub{print "W:",$_[0]};{open(my $f,">","file");read($f,my $s,1);}print "done";'],
 ['hook-die','$^W=1;$SIG{__WARN__}=sub{die "caught\n" if $_[0] =~ /unable/};eval{open(my $f,">","file");read($f,my $s,1);};print $@,"done";'],
 ['io-held','$^W=1;my $io;{open(my $f,">","file");$io=*{$f}{IO};read($f,my $s,1);}print "held|";$io=undef;print "done";'],
 ['alias','$^W=1;{open(my $f,">","file");my $g=$f;read($f,my $s,1);$f=undef;print "held|";}print "done";'],
 ['explicit-close','$^W=1;{open(my $f,">","file");read($f,my $s,1);print close($f)?1:0;}print "done";'],
 ['read-only','$^W=1;{open(my $f,"<","file");print $f "X";}print "done";'],
 ['destroy-io','package A;sub DESTROY{open(my $f,">","file");print $f "X";close($f);print "D"}package main;{my $o=bless {},"A"}print "done";'],
];
for(const[name,code]of cases)test('M49 implicit close '+name,async()=>{const dir=fs.mkdtempSync(path.join(os.tmpdir(),'z80perl-m49-'));try{fs.writeFileSync(path.join(dir,'file'),'ABCDE\n');fs.writeFileSync(path.join(dir,'case.pl'),code);const p=spawnSync(path.resolve('build/m0/reference/perl-5.44.0/perl'),['case.pl'],{cwd:dir});assert.equal(p.status,0,String(p.stderr));const a=await ExecutionSession.create(metadata,imageText,[source(code)],{storageBytes:formatMedia([{name:'file',bytes:Buffer.from('ABCDE\n')}]),maxTstates:350000000});const r=run(a);assert.equal(r.exitCode,0,JSON.stringify({stdout:r.stdout,stderr:r.stderr,tstates:r.tstates}));assert.equal(r.stdout,String(p.stdout));assert.equal(r.stderr,String(p.stderr));assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);}finally{fs.rmSync(dir,{recursive:true,force:true})}});
