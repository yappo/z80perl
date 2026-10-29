import fs from'node:fs';import path from'node:path';import os from'node:os';import{spawnSync}from'node:child_process';import test from'node:test';import assert from'node:assert/strict';import{formatMedia,inspectMedia}from'../../tools/m45/media.mjs';
import{ExecutionSession,imageText,metadata,source,run,s}from'../bank-b6/fixture.mjs';import{checkBankOwnership}from'../../tools/shared/bank-inspect.mjs';
const lib=path.resolve('build/m0/reference/perl-5.44.0/lib'),perl=path.dirname(lib)+'/perl';
const cases=[
['bytes-read',String.raw`open my$f,"<:utf8","in";my$s;{use bytes;print read($f,$s,1),":",length($s),":",utf8::is_utf8($s)||0,":",tell($f),"\n";}print unpack("H*",$s);`],
['separator-latin1',String.raw`open my$f,"<:utf8","in";local $/=chr(233);my$l=<$f>;print length($l),":",ord($l);`],
['binmode-empty',String.raw`open my$f,"<:utf8","in";binmode$f,"";my$l=<$f>;print length($l),":",utf8::is_utf8($l)||0;`],
['binmode-pending',String.raw`open my$f,"<:encoding(UTF-8)","singlebad";my$s;read($f,$s,1);print $s;binmode$f,"";while(read($f,$s,1)){print $s;}print tell($f),":",eof($f)||0;`],
['encoding-pending',String.raw`open my$f,"<:encoding(UTF-8)","singlebad";my$s;while(read($f,$s,1)){print $s,":",tell($f),":",eof($f)||0,"\n";}`],
['encoding-scalar-fallback',String.raw`$SIG{__WARN__}=sub{};open my$f,">:encoding(UTF-8)","out";print $f chr(0x110000).chr(0xd800);close$f;`],

['raw-wide-warning',String.raw`my$s=chr(256);open my$f,">","out";print $f $s;close$f;print length($s),"\n";`],
['wide-warning-hook',String.raw`my$s=chr(256);$SIG{__WARN__}=sub{$s="changed";print "hook\n"};open my$f,">","out";print $f "prefix",$s,"suffix";close$f;print $s,"\n";`],
['separator-warning-hook',String.raw`$SIG{__WARN__}=sub{print STDERR "hook\n"};open my$f,">","out";{local $,=chr(256);print $f "a","b";}close$f;`],
['wide-warning-fatal','BEGIN{${^WARNING_BITS}=pack("H*","000000000000000000000003");}'+String.raw`open my$f,">","out";eval{print $f chr(256)};print $@;close$f;`],
['read-characters',String.raw`open my$f,"<:utf8","in";my$s;while(my$n=read($f,$s,1)){print $n,":",length($s),":",ord($s),":",tell($f),"\n";}print length($s),":",utf8::is_utf8($s)||0,"\n";`],
['read-offset',String.raw`open my$f,"<:utf8","in";my$s=chr(233).chr(128512);print read($f,$s,1,-1),":",length($s),":",ord(substr($s,1)),"\n";print read($f,$s,1,4),":",length($s),":",ord(substr($s,4)),"\n";`],
['raw-read-unicode-target',String.raw`open my$f,"<","latin";my$s=chr(128512);print read($f,$s,1,1),":",length($s),":",ord(substr($s,1)),":",utf8::is_utf8($s)||0,"\n";`],
['utf8-records',String.raw`open my$f,"<:utf8","in";while(my$l=<$f>){print length($l),":",ord($l),":",utf8::is_utf8($l)||0,":",tell($f),"\n";}`],
['encoding-records',String.raw`open my$f,"<:encoding(UTF-8)","in";while(my$l=<$f>){print length($l),":",ord($l),":",utf8::is_utf8($l)||0,":",tell($f),"\n";}`],
['fixed-records',String.raw`open my$f,"<:utf8","in";local $/=\1;while(my$l=<$f>){print length($l),":",ord($l),":",tell($f),"\n";}`],
['print-layers',String.raw`my$s=chr(233).chr(12354).chr(128512);open my$f,">:utf8","out";print $f $s;close$f;open$f,">:encoding(UTF-8)","out2";print $f $s;close$f;print length($s),":",utf8::is_utf8($s)||0,"\n";`],
['encoding-invalid',String.raw`open my$f,"<:encoding(UTF-8)","bad";my$l=<$f>;print length($l),":",utf8::is_utf8($l)||0,":",$l;`],
['binmode-seek',String.raw`open my$f,"<","in";binmode$f,":utf8";my$l=<$f>;print length($l),":",tell($f),"\n";seek$f,0,0;binmode$f,":raw";$l=<$f>;print length($l),":",tell($f),"\n";`],
];
for(const[name,code]of cases)test('M52 IO '+name,async()=>{const dir=fs.mkdtempSync(path.join(os.tmpdir(),'z80perl-m52-'));try{const files=[{name:'singlebad',bytes:Buffer.from([255])},{name:'latin',bytes:Buffer.from([233])},{name:'in',bytes:Buffer.from('éあ😀\n次\n')},{name:'bad',bytes:Buffer.from([0x61,0xe3,0x81,0x62,0xff,10])}];for(const f of files)fs.writeFileSync(path.join(dir,f.name),f.bytes);const p=spawnSync(perl,['-I'+lib,'-e','#line 1 "case.pl"\n'+code],{cwd:dir});assert.equal(p.status,0,p.stderr.toString());const a=await ExecutionSession.create(metadata,imageText,[source(code),...(name==='bytes-read'?[{...source(fs.readFileSync(lib+'/bytes.pm'),'lib/bytes.pm'),kind:'module'}]:[])],{storageBytes:formatMedia(files,{bytes:32768}),maxTstates:500000000});const r=run(a);assert.equal(r.exitCode,0,r.stderr);assert.deepEqual(Buffer.from(a.machine.stdout),p.stdout);assert.deepEqual(Buffer.from(a.machine.stderr),p.stderr);for(const f of inspectMedia(a.machine.storage.bytes).files)assert.deepEqual(Buffer.from(f.bytes),fs.readFileSync(path.join(dir,f.name)),f.name);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);}finally{fs.rmSync(dir,{recursive:true,force:true});}});
