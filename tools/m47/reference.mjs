import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import {spawnSync} from 'node:child_process';
const perl=path.resolve('build/m0/reference/perl-5.44.0/perl'),root=path.resolve('build/m47/reference');
const cases=[
 ['paragraph','local $/="";while(my $x=readline($f)){print unpack("H*",$x),"|",$.,"|",tell($f),";"}', '\n\na\nb\n\n\n\nc\n'],
 ['slurp-empty','local $/=undef;for(1..3){my $s=readline($f);print defined($s)?"D".length($s):"U",":",$.,";"}',''],
 ['line-position','my $x=readline($f);print $.,"|";seek($f,0,0);print $.,"|";$x=readline($f);print $.,"|";close($f);print $.,"|";','a\nb\n'],
 ['local-line','my $x=readline($f);{local $.=10;$x=readline($f);print $.,"|";}print $.,"|";$x=readline($f);print $.,"|";','a\nb\nc\n'],
 ['read-tell-line','my $x;read($f,$x,1);print defined($.)?$.:"U","|";tell($f);print defined($.)?$.:"U","|";readline($f);print $.,"|";','a\nb\n'],
 ['select','my $a=select();print ref($a),":",$a,"|";my $b=select($f);select(STDOUT);print ref($b),":",$b,"|",ref(select($f));select(STDOUT);','a'],
 ['fixed','local $/=\\3;while(my $x=<$f>){print unpack("H*",$x),":",$.,";"}','abcde0'],
 ['separator-overlap','local $/="aba";while(my $x=<$f>){print $x,"|"}','ababaabaend'],
 ['output-separators','local $,="|";local $\\="!";print STDOUT "a","b";print STDOUT ();',''],
];
fs.mkdirSync(root,{recursive:true});const out=[];
for(const [name,body,data]of cases){const cwd=path.join(root,name);fs.mkdirSync(cwd,{recursive:true});fs.writeFileSync(path.join(cwd,'file'),data);const code='open(my $f,"<","file");'+body;fs.writeFileSync(path.join(cwd,'case.pl'),code);const r=spawnSync(perl,['case.pl'],{cwd,encoding:'utf8'});out.push({name,code,data,status:r.status,stdout:r.stdout,stderr:r.stderr});assert.equal(r.status,0,name+r.stderr);}
fs.writeFileSync(path.join(root,'results.json'),JSON.stringify({perl:'5.44.0',z80:false,cases:out},null,2));console.log(out.map(x=>({name:x.name,stdout:x.stdout,stderr:x.stderr})));
