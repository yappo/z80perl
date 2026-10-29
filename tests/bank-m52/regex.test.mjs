import fs from 'node:fs';import path from 'node:path';import{spawnSync}from'node:child_process';import test from'node:test';import assert from'node:assert/strict';
import{ExecutionSession,imageText,metadata,source,run,s}from'../bank-b6/fixture.mjs';import{checkBankOwnership}from'../../tools/shared/bank-inspect.mjs';
const lib=path.resolve('build/m0/reference/perl-5.44.0/lib'),perl=path.dirname(lib)+'/perl';
const cases=[
['class-fold','use utf8;for my$s("é","ς","K","K","ſ","😀"){print $s=~/[É]/i?1:0,$s=~/[Α-Ω]/i?1:0,$s=~/[a-z]/i?1:0,"\\n";}'],
['ascii-fold',String.raw`for my$s("A","a","Z","z","0"){print $s=~/[a-z]/i?1:0,$s=~/[A-Z]/i?1:0,$s=~/[abc]/i?1:0,"
";}`],

['casefold','use utf8;for my$s("é","ss","ß","ς","K","ſ"){print $s=~/É/i?1:0,$s=~/ß/i?1:0,$s=~/ss/i?1:0,$s=~/Σ/i?1:0,$s=~/K/i?1:0,$s=~/s/i?1:0,"\\n";}'],
['wide-escapes',String.raw`my$s=chr(128512).chr(256);print $s=~/\x{1f600}\x{100}/?1:0,":",$s=~/[\x{100}-\x{10ffff}]+/?1:0,"\n";`],
['literal-captures','use utf8;my$s="あé😀";$s=~/(é)(😀)/;print length($1),":",ord($1),":",ord($2),":",$-[0],":",$+[1],"\\n";'],
['dot-global','use utf8;my$s="あé😀";while($s=~/(.)/g){print ord($1),":",pos($s),":",$-[0],":",$+[0],":",utf8::is_utf8($s)||0,"\\n"}print length($s),"\\n";'],
['ranges','use utf8;for my$s("あ","é","😀"){print $s=~/[ぁ-ん]/?1:0,":",$s=~/[À-ÿ]/?1:0,"\\n";}'],
['properties','use utf8;for my$s("あ","é","٣","　","́"){print $s=~/\\w/?1:0,$s=~/\\d/?1:0,$s=~/\\s/?1:0,"\\n";}my$b=chr(233);my$u=$b;utf8::upgrade($u);print $b=~/\\w/?1:0,$u=~/\\w/?1:0,"\\n";'],
['position-set','use utf8;my$s="あé😀";pos($s)=1;$s=~/\\G(.)/g;print ord($1),":",pos($s),"\\n";pos($s)=-1;$s=~/\\G(.)/g;print ord($1),":",pos($s),"\\n";pos($s)=undef;print length($s),":",utf8::is_utf8($s)||0,"\\n";'],
['substitute-split','use utf8;my$s="あé😀";my@a=split //,$s;print join(":",map ord($_),@a),"\\n";my$n=$s=~s/./X/g;print $n,":",$s,"\\n";'],
['boundary','use utf8;my$s="あ é";my@a=$s=~/(\\b.\\b)/g;print join(":",map ord($_),@a),"\\n";'],
];
for(const[name,code]of cases)test('M52 regex '+name,async()=>{const p=spawnSync(perl,['-I'+lib,'-e','#line 1 "case.pl"\n'+code]);assert.equal(p.status,0,p.stderr.toString());const a=await ExecutionSession.create(metadata,imageText,[source(code),{...source(fs.readFileSync(lib+'/utf8.pm'),'lib/utf8.pm'),kind:'module'}],{maxTstates:550000000});const r=run(a);assert.equal(r.exitCode,0,r.stderr);assert.deepEqual(Buffer.from(a.machine.stdout),p.stdout);assert.deepEqual(Buffer.from(a.machine.stderr),p.stderr);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);});
