import test from 'node:test';import assert from 'node:assert/strict';import fs from 'node:fs';import os from 'node:os';import path from 'node:path';import{spawnSync}from'node:child_process';
import{ExecutionSession,imageText,metadata,source,run,s}from'../bank-b6/fixture.mjs';import{formatMedia}from'../../tools/m45/media.mjs';import{checkBankOwnership}from'../../tools/shared/bank-inspect.mjs';
const cases=[
 ['read-numeric','$^W=1;open(my $f,"<","file");my $n;my $s;print read($f,$s,$n),read($f,$s,"bad"),read($f,$s,1,undef);close($f);'],
 ['read-offset-order','$^W=1;open(my $f,"<","file");my ($n,$o);my $s;print read($f,$s,$n,$o);close($f);'],
 ['seek-order','$^W=1;open(my $f,"<","file");my $n;print seek($f,"bad",$n);close($f);'],
 ['warning-before-bad-handle','$^W=1;my $f;my $n;print defined(read($f,my $s,$n))?1:0;'],
 ['read-warning-hook','$^W=1;open(my $f,"<","file");my $n;$SIG{__WARN__}=sub{print "W:",$_[0];$n=2};my $s;print read($f,$s,$n),"|",$s,"|",$n;close($f);'],
 ['seek-warning-hook','$^W=1;open(my $f,"<","file");my $n="bad";my $o;$SIG{__WARN__}=sub{print "W:",$_[0];$n=2;$o=0};print seek($f,$n,$o),"|",tell($f),"|",$n;close($f);'],
 ['fatal-number','BEGIN{${^WARNING_BITS}=pack("H*","0000000c");}open(my $f,"<","file");eval{read($f,my $s,"bad")};print $@;close($f);'],
 ['cast-hook-assignment','$^W=1;my ($f,$n);open(my $g,"<","file");$SIG{__WARN__}=sub {print "W:",$_[0];$f=$g};print defined(read($f,my $s,$n))?1:0;close($g);'],
 ['numeric-hook-handle','$^W=1;open(my $f,"<","file");open(my $g,"<","file");read($g,my $t,2);my $n;$SIG{__WARN__}=sub {print "W:",$_[0];$f=$g};my $s;print read($f,$s,1,$n),"|",$s;close($f);close($g);'],
 ['read-negative-before-offset','$^W=1;open(my $f,"<","file");my $s;my $o;eval{read($f,$s,-1,$o)};print $@,"|",defined($s)?1:0;close($f);'],
 ['read-destination-before-warning','$^W=1;open(my $f,"<","file");my ($s,$n);$SIG{__WARN__}=sub{print defined($s)?"D":"U"};print read($f,$s,$n);close($f);'],
 ['temporary-handle','sub fh {open(my $f,"<","file");return $f}my $s;print read(fh(),$s,2),"|",$s;'],
];
for(const[name,code]of cases)test('M49 '+name,async()=>{const dir=fs.mkdtempSync(path.join(os.tmpdir(),'z80perl-m49-'));try{fs.writeFileSync(path.join(dir,'file'),'ABCDE');fs.writeFileSync(path.join(dir,'case.pl'),code);const p=spawnSync(path.resolve('build/m0/reference/perl-5.44.0/perl'),['case.pl'],{cwd:dir});assert.equal(p.status,0,String(p.stderr));const a=await ExecutionSession.create(metadata,imageText,[source(code)],{storageBytes:formatMedia([{name:'file',bytes:Buffer.from('ABCDE')}]),maxTstates:250000000});const r=run(a);assert.equal(r.exitCode,0,JSON.stringify({stdout:r.stdout,stderr:r.stderr,tstates:r.tstates}));assert.equal(r.stdout,String(p.stdout));assert.equal(r.stderr,String(p.stderr));assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);}finally{fs.rmSync(dir,{recursive:true,force:true})}});
