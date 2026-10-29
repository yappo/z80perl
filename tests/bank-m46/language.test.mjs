import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {formatMedia,inspectMedia} from '../../tools/m45/media.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const perl=path.resolve('build/m0/reference/perl-5.44.0/perl');
const cases=[
 ['read','open(my $f,"<","file");my $s="old text";print read($f,$s,2),"|",$s,"|",tell($f),"|",eof($f),"|",close($f);'],
 ['all-modes','for my $m ("<",">",">>","+<","+>","+>>"){my $f;print open($f,$m,"file"),":",tell($f),":";close($f);}'],
 ['write','open(my $f,">","file");print $f "a", "b", 42;print tell($f),"|",close($f);'],
 ['print-block','open(my $f,">","file");print {$f} "ab";print($f "cd");close($f);'],
 ['seek','open(my $f,"+<","file");print seek($f,2,0),tell($f),seek($f,-1,1),tell($f),seek($f,-1,2),tell($f);print $f "Z";'],
 ['offset','open(my $f,"<","file");my $s="abcde";print read($f,$s,2,-2),":",$s,"|";print read($f,$s,2,8),":",length($s),":",unpack("H*",$s);'],
 ['alias','open(my $f,"<","file");my $g=$f;my $s;read($g,$s,1);print $s,tell($f),ref($f),"|",ref(*{$f}{IO}),"|";close($g);print tell($f);'],
 ['glob','open(FH,"<","file");*OTHER=*FH;my $s;read(OTHER,$s,1);print $s,tell(FH);close(FH);'],
 ['missing','my $f;print defined(open($f,"<","missing"))?1:0,"|",0+$!,"|",ref($f);'],
 ['binmode','open(my $f,"<","file");print binmode($f),binmode($f,":raw"),"|",close($f);'],
 ['empty','open(my $f,">","file");close($f);open($f,"<","file");my $s="old";print eof($f),read($f,$s,9),":",length($s);'],
 ['closed-errors','open(my $f,"<","file");close($f);for my $x (read($f,my $s,1),tell($f),seek($f,0,0),close($f),binmode($f),eof($f)){print defined($x)?"D[$x]":"U","|";}'],
 ['closed-warnings','$^W=1;open(my $f,"<","file");close($f);my $s;my $n=read($f,$s,1);$n=tell($f);$n=seek($f,0,0);$n=close($f);$n=binmode($f);$n=eof($f);print $f "x";print "done";'],
 ['unopened-warnings','$^W=1;my $f;my $n=read($f,my $s,1);$n=tell($f);$n=seek($f,0,0);$n=close($f);$n=binmode($f);$n=eof($f);print "done";'],
 ['warning-hook','$^W=1;open(my $f,"<","file");close($f);$SIG{__WARN__}=sub{print "W:",$_[0];$!=22};my $n=read($f,my $s,1);print defined($n)?"D":"U",0+$!;'],
 ['undefined-warning-hook','$^W=1;my $f;$SIG{__WARN__}=sub{print "W:",$_[0]};my $n=read($f,my $s,1);print defined($n)?"D":"U",0+$!;'],
 ['read-errors','open(my $f,"<","file");my $s="x";eval{read($f,$s,-1)};print $@;eval{read($f,$s,1,-2)};print $@;'],
 ['raw-mode','open(my $f," +< :raw ","file");print binmode($f,"");print $f "XYZ";close($f);eval{open($f,"wrong","file")};print $@;eval{open($f,"","file")};print $@;'],
 ['package-handle','package A;open(my $f,"<","file");print *{$f}{NAME},"|",*{$f}{PACKAGE},"|",ref(*{$f}{IO});'],
 ['print-undef','$^W=1;open(my $f,">","file");my $x;print $f "a",$x,"b";close($f);'],
 ['print-undef-hook','$^W=1;open(my $f,">","file");my $x;$SIG{__WARN__}=sub{print "W:",$_[0];$x="changed"};print $f "a",$x,"b";close($f);'],
 ['independent','open(my $f,"<","file");open(my $g,"<","file");my $s;read($f,$s,3);print tell($f),tell($g);read($g,$s,2);print $s;'],
 ['local-glob','open(FH,"<","file");{local *FH;open(FH,">","other");print FH "x";close(FH);}my $s;read(FH,$s,2);print $s;'],
 ['unwind','my $g;eval{open(my $f,"<","file");$g=$f;die "stop\\n"};my $s;print read($g,$s,2),$s;close($g);'],
 ['large-binary','open(my $f,"+>","file");my $s=pack("C*",0,255,65,10)x16385;print $f $s;print tell($f),"|";seek($f,0,0);my $t;print read($f,$t,70000),"|",length($t),"|",$s eq $t;close($f);'],
 ['fatal-io-warning','BEGIN{${^WARNING_BITS}=pack("H*","0030");}open(my $f,"<","file");close($f);$SIG{__DIE__}=sub{print "D:",$_[0]};eval{read($f,my $s,1)};print "E:",$@;'],
 ['fatal-print-warning','BEGIN{${^WARNING_BITS}=pack("H*","000000000000000000000c");}open(my $f,">","file");my $x;eval{print $f "a",$x,"b"};print $@;'],
 ['undefined-print','my $f;eval{print {$f} "x"};print $@;'],
 ['stream-error-close','$^W=1;open(my $f,">","file");my $n=read($f,my $s,1);print defined($n)?"D":"U",0+$!,"|",close($f),"|",0+$!;open($f,"<","file");print close($f);'],
 ['method-names','package A;sub read{3}sub open{4}package main;print A->read(),A->open();'],
];
for(const [name,code]of cases)test(name+' matches fixed Perl output and resulting file bytes',async()=>{
 const dir=fs.mkdtempSync(path.join(os.tmpdir(),'z80perl-m46-'));let reference;
 try{fs.writeFileSync(path.join(dir,'file'),'ABCDE');fs.writeFileSync(path.join(dir,'case.pl'),code);reference=spawnSync(perl,['case.pl'],{cwd:dir,encoding:null});assert.equal(reference.status,0,String(reference.stderr));
 const expected=fs.readFileSync(path.join(dir,'file'));
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{storageBytes:formatMedia([{name:'file',bytes:Buffer.from('ABCDE')}]),maxTstates:250000000});const r=run(a);
 assert.equal(r.status,'normal',JSON.stringify({name,code,status:r.status,stderr:r.stderr,exit:r.exitCode,tstates:r.tstates}));assert.equal(r.stdout,reference.stdout.toString());assert.equal(r.stderr,reference.stderr.toString());assert.deepEqual(Buffer.from(inspectMedia(a.machine.storage.bytes).files.find(f=>f.name==='file').bytes),expected);
 assert.deepEqual(checkBankOwnership(a.machine.memory,s,{machineRoots:true}).problems,[]);
 }finally{fs.rmSync(dir,{recursive:true,force:true});}
});
