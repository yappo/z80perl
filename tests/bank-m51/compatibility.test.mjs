import fs from 'node:fs';import path from 'node:path';import {spawnSync} from 'node:child_process';
import test from 'node:test';import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const lib=path.resolve('build/m0/reference/perl-5.44.0/lib'),perl=path.dirname(lib)+'/perl';
const cases=[
 ['core-lazy',String.raw`BEGIN{print exists($CORE::{length})?1:0,"\n"}my $f=\&CORE::length;BEGIN{print exists($CORE::{length})?1:0,"\n"}print $f->("abc"),"\n";`],
 ['core-user-definition',String.raw`BEGIN{$SIG{__WARN__}=sub{}}sub CORE::length {42}my $f=\&CORE::length;print $f->("abc"),"\n";`],
 ['native-redefinition','sub utf8::native_to_unicode {42} print utf8::native_to_unicode(7);BEGIN{*utf8::unicode_to_native=sub{43}}print utf8::unicode_to_native(8);'],
 ['core-defaults','$_="65";my $c=\\&CORE::chr;my $o=\\&CORE::ord;my $l=\\&CORE::length;print $c->(),":",$o->(),":",$l->(),"\\n";eval{$l->(1,2)};print $@;my $i=\\&CORE::index;eval{$i->(1)};print $@;'],
 ['prototype-slurpy','sub f ($;@){print scalar(@_),":",join(",",@_),"\\n"}my @a=(1,2);f(@a);f(@a,@a);sub g (;$$){print scalar(@_),"\\n"}g();g(1);g(1,2);'],
 ['prototype-optional-precedence','sub a(;$){($_[0]//9)+10}sub b($;){$_[0]+10}my $x=a 2>3;my $y=b 2>3;print $x,":",$y,"\\n";'],
 ['unicode-names','use utf8;package 日本;sub 値 {$_[0]+1}package main;my $é=7;print 日本::値($é),"\\n";my $名="日本::値";print $名->(9),"\\n";'],
 ['unicode-destructor','use utf8;package 雪;sub DESTROY{my $r=ref($_[0]);print length($r),":",ord($r),":",utf8::is_utf8($r)||0,"\\n"}package main;my $o=bless {},"雪";$o=undef;print "end\\n";'],
 ['class-first-byte-name',String.raw`my $c=chr(233);my $o=bless {},$c;my $u=$c;utf8::upgrade($u);my $p=bless {},$u;for my $v($o,$p){my$r=ref$v;print length($r),":",ord($r),":",utf8::is_utf8($r)||0,"\n"}`],
 ['latin1-class-name','use utf8;package é;sub f {7}package main;my $c=chr(233);my $o=bless {},$c;my $r=ref $o;print $o->f(),":",length($r),":",ord($r),":",utf8::is_utf8($r)||0,":",$o->isa("é")||0,"\\n";'],
 ['latin1-symbolic-name','use utf8;our $é=7;my $n=chr(233);print ${$n},"\\n";sub é {8}print $n->(),"\\n";'],
 ['print-words','my $s="a";print $s eq "a",":",$s ne "b",":",$s lt "b",":",$s le "a",":",$s gt "0",":",$s ge "a",":",$s cmp "b",":",$s x 2,"\\n";'],
 ['string-increment','my $s="az";utf8::upgrade($s);$s++;print $s,":",utf8::is_utf8($s)||0,"\\n";'],
 ['scoped-utf8','use utf8;my $s="é";{no utf8;my $t="é";print length($t),":",utf8::is_utf8($t)||0,"\\n";}print length($s),":",utf8::is_utf8($s)||0,"\\n";'],
];
for(const[name,code]of cases)test('M51 compatibility '+name,async()=>{const p=spawnSync(perl,['-I'+lib,'-e','#line 1 "case.pl"\n'+code]);assert.equal(p.status,0,p.stderr.toString());const sources=[source(code),...['utf8','bytes'].map(n=>({...source(fs.readFileSync(lib+'/'+n+'.pm'),'lib/'+n+'.pm'),kind:'module'}))];const a=await ExecutionSession.create(metadata,imageText,sources,{maxTstates:450000000});const r=run(a);assert.equal(r.exitCode,0,r.stderr);assert.deepEqual(Buffer.from(a.machine.stdout),p.stdout);assert.deepEqual(Buffer.from(a.machine.stderr),p.stderr);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);});
