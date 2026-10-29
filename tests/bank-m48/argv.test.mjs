import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';import os from 'node:os';import path from 'node:path';import {spawnSync} from 'node:child_process';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {formatMedia} from '../../tools/m45/media.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const perl=path.resolve('build/m0/reference/perl-5.44.0/perl');
const cases=[
 ['diamond','@ARGV=("a","empty","b");while(<>){print $ARGV,":",$.,":",$_,"|"}print scalar(@ARGV);'],
 ['safe','@ARGV=("a","-","b");while(<<>>){print $ARGV,":",$.,":",$_,"|"}'],
 ['stdin','while(<>){print $ARGV,":",$.,":",$_,"|"}'],
 ['mixed-stdin','my $x=<STDIN>;print "S:",$x;@ARGV=("-");while(<ARGV>){print "A:",$.,":",$_}'],
 ['readline','@ARGV=("a","b");my @x=readline;print @x,"|",$.,"|",$ARGV;'],
 ['readline-call','@ARGV=("a","b");my @x=readline();print @x;'],
 ['eof','@ARGV=("empty","a","b");print eof()?"T":"F";while(<>){print eof()?"T":"F",eof(ARGV)?"T":"F",$_}'],
 ['slurp','@ARGV=("empty","a","b");local $/=undef;while(<>){print $ARGV,":",length($_),"|"}'],
 ['restart','@ARGV=("a");my @x=<>;@ARGV=("b");my @y=<>;print @x,@y,$.;'],
 ['missing','@ARGV=("missing","a");while(<>){print $_}'],
 ['missing-middle','@ARGV=("a","missing","b");my @x=<>;print @x;'],
 ['warning-hook','$SIG{__WARN__}=sub{print "W:",$_[0]};@ARGV=("missing","a");while(<>){print $_}'],
 ['traditional-stdin','@ARGV=("-");while(<>){print $_}'],
 ['local-argv','@ARGV=("a");{local @ARGV=("b");my @x=<>;print @x;}my @y=<>;print @y;'],
 ['stdin-read','@ARGV=("-");print scalar(<ARGV>);my $s;print read(ARGV,$s,1),$s;print scalar(<STDIN>);'],
 ['warning-middle','$SIG{__WARN__}=sub{print "warn\\n"};@ARGV=("a","missing","b");my @x=<>;print @x;'],
 ['warning-mutates','$SIG{__WARN__}=sub{@ARGV=("b");$_="changed"};@ARGV=("missing","a");while(<>){print $_}'],
 ['warning-dies','$SIG{__WARN__}=sub{die "hook\\n"};@ARGV=("missing","a");eval{my @x=<>};print $@,scalar(@ARGV);'],
];
for(const[name,code]of cases)test('M48 ARGV '+name,async()=>{
 const files={a:'a\n0',b:'b\nc\n',empty:'','-':'literal\n'},stdin=Buffer.from('in\nend');
 const dir=fs.mkdtempSync(path.join(os.tmpdir(),'z80perl-m48-argv-'));
 try{for(const[n,data]of Object.entries(files))fs.writeFileSync(path.join(dir,n),data);fs.writeFileSync(path.join(dir,'case.pl'),code);
 const p=spawnSync(perl,['case.pl'],{cwd:dir,input:stdin});assert.equal(p.status,0,String(p.stderr));
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{stdinBytes:stdin,storageBytes:formatMedia(Object.entries(files).map(([name,data])=>({name,bytes:Buffer.from(data)}))),maxTstates:350000000});
 const r=run(a);assert.equal(r.status,'normal',JSON.stringify({stderr:r.stderr,exit:r.exitCode,stdout:r.stdout,tstates:r.tstates}));assert.equal(r.exitCode,0,r.stderr);
 assert.equal(r.stdout,p.stdout.toString());assert.equal(r.stderr,p.stderr.toString());assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
 }finally{fs.rmSync(dir,{recursive:true,force:true});}
});

test('M48 safe diamond treats special open spellings literally',async()=>{
 const names=['+<a','>a','a|',' a','a ','+'];
 const code='@ARGV=("'+names.join('\",\"')+'");while(<<>>){print $_}';
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{storageBytes:formatMedia(names.map(name=>({name,bytes:Buffer.from(name+'\n')}))),maxTstates:350000000});
 const r=run(a);assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,names.join('\n')+'\n');assert.equal(r.stderr,'');
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
for(const name of ['+<a','a|'])test('M48 traditional diamond rejects unsupported open form '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source('@ARGV=("'+name+'");my $x=<>;print "wrong";')],{storageBytes:formatMedia([{name,bytes:Buffer.from('data\n')}]),maxTstates:150000000});
 const r=run(a);assert.equal(r.exitCode,32);assert.equal(r.stdout,'');
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
