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
 ['reopen-line','my $x=<$f>;print $.,"|";open($f,"<","file");print $.,"|";$x=<$f>;print $.,"|";close($f);print $.;','a\nb\n'],
 ['implicit-handles','my $x=<$f>;print tell,":",eof,"|";$x=<$f>;print tell(),":",eof,"|";my $old=select($f);my $c=close;select($old);print $c,":",$.;','a\nb'],
 ['lines','my $x=readline($f);print $x,$.,"|",tell($f),"|";$x=<$f>;print $x,$.,"|",eof($f);','a\n0'],
 ['list','my @x=<$f>;print scalar(@x),":",@x,"|",$.;','a\nb\n0'],
 ['while-implicit','while(<$f>){print "[",$_,"]",$.;}print defined($_)?"D":"U";','a\n0'],
 ['while-my','while(my $x=readline($f)){print "[",$x,"]",$.;}','a\n0'],
 ['while-assign','my $x;while($x=<$f>){print "[",$x,"]",$.;}','a\n0'],
 ['paragraph','local $/="";while(my $x=<$f>){print unpack("H*",$x),"|",$.,"|",tell($f),";"}','\n\na\nb\n\n\n\nc\n'],
 ['slurp-empty','local $/=undef;for(1..3){my $x=<$f>;print defined($x)?"D".length($x):"U",":",$.,"|";}',''],
 ['custom','local $/="aba";my @x=<$f>;print join("|",@x),":",$.;','ababaabaend'],
 ['fixed','local $/=\\3;my @x=<$f>;print join("|",@x),":",$.;','abcde0'],
 ['local-line','my $x=<$f>;{local $.=10;$x=<$f>;print $.,"|";}print $.,"|";$x=<$f>;print $.,"|";','a\nb\nc\n'],
 ['seek-line','my $x=<$f>;print $.,"|";seek($f,0,0);print $.,"|";$x=<$f>;print $.,"|";close($f);print $.,"|";','a\nb\n'],
 ['mixed-read','print scalar(<$f>),tell($f),"|";my $s;print read($f,$s,1),$s,tell($f),"|";print scalar(<$f>),tell($f);','a\nbc\n0'],
 ['stdin','my $x=<STDIN>;print $x,tell(STDIN),"|";my $s;print read(STDIN,$s,2),$s,"|";print scalar(<STDIN>),eof(STDIN);',''],
 ['select','my $a=select($f);my $b=select(STDOUT);print ref($a),":",$a,"|",ref($b),"|",select();',''],
 ['select-write','open(my $g,">","out");my $old=select($g);print "a","b";select($old);print "done";close($g);',''],
 ['separators','local $,="|";local $\\="!";print STDOUT "a","b";print STDOUT ();print "c","d";',''],
 ['standard-glob','*OUT=*STDOUT;print OUT "a";print STDERR "b";',''],
 ['separator-rejection','for my $n (0,-2,undef,"abc"){eval{$/=\\$n};print $@;}eval{$/=[]};print $@;print scalar(<$f>);','a\nb'],
 ['separator-nested','{local $/="|";print scalar(<$f>);{local $/=undef;print scalar(<$f>);}}','a|b\nc'],
 ['selected-warning','$^W=1;open(my $g,">","out");my $old=select($g);my $x;$SIG{__WARN__}=sub{select(STDOUT);print "warning"};print "a",$x,"b";select($old);close($g);',''],
 ['readline-errors','$^W=1;close($f);my @x=readline($f);print scalar(@x),"|";open($f,">","file");my $x=readline($f);print defined($x)?"D":"U";close($f);','a'],
 ['local-last','open(my $g,"<","file");my $x=<$f>;{local $.;$x=<$g>;$x=<$g>;print $.,"|";}print $.,"|";','a\nb\n'],
 ['no-implicit-in-if','if(readline($f)){print "yes"}print defined($_)?"D":"U";','0'],
 ['long','my $a=<$f>;my $b=<$f>;print length($a),":",length($b),":",tell($f);','x'.repeat(5000)+'\n'+'y'.repeat(1100)],
];
for(const [name,body,data]of cases)test(name+' matches pinned Perl',async()=>{
 const dir=fs.mkdtempSync(path.join(os.tmpdir(),'z80perl-m47-'));const code='open(my $f,"<","file");'+body;const stdin=Buffer.from('in\nABC\n0');
 try{fs.writeFileSync(path.join(dir,'file'),data);fs.writeFileSync(path.join(dir,'case.pl'),code);const ref=spawnSync(perl,['case.pl'],{cwd:dir,input:stdin});assert.equal(ref.status,0,String(ref.stderr));const a=await ExecutionSession.create(metadata,imageText,[source(code)],{storageBytes:formatMedia([{name:'file',bytes:Buffer.from(data)}]),stdinBytes:stdin,maxTstates:300000000});const r=run(a);assert.equal(r.status,'normal',JSON.stringify({status:r.status,exit:r.exitCode,stderr:r.stderr,stdout:r.stdout,tstates:r.tstates}));assert.equal(r.stdout,ref.stdout.toString());assert.equal(r.stderr,ref.stderr.toString());for(const f of inspectMedia(a.machine.storage.bytes).files)assert.deepEqual(Buffer.from(f.bytes),fs.readFileSync(path.join(dir,f.name)));assert.deepEqual(checkBankOwnership(a.machine.memory,s,{machineRoots:true}).problems,[]);
 }finally{fs.rmSync(dir,{recursive:true,force:true});}
});
