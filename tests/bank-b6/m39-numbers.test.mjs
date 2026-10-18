import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m39/reference.mjs';
const cases=[
 ['increment-isa','*{"1::f"}=sub{1};*{"2::f"}=sub{2};@A::ISA=(1);print A->f();++$A::ISA[0];print A->f();'],
 ['negate-string','my @a=("foo","-foo","+foo","","abc12"," foo","12foo","_x","Inf","NaN","-12foo");for my $s (@a){print -$s,":"}'],
 ['negate-seen','my $s="foo";my $n=$s+0;print -$s;'],
 ['negate-constant','sub f{$_[0]="x"};eval {f(-"foo")};print $@;'],
 ['split-limit','print join(":",split /,/,"a,b,c",65536);'],

 ['exponent-pv','print "1e19"+0,":","1.0e19"+0,":","9007199254740993e0"+0;'],
 ['format-special','print sprintf("%d:%u:%x:%+8d:%08d", "Inf", "NaN", "-Inf", "Inf", "Inf");'],
 ['readonly-float','sub f {$_[0]=3};eval {f(1.5+2)};print $@;'],
 ['readonly-pv','sub f {$_[0]=3};eval {f("12"+2)};print $@;'],
 ['wide-positions','my $s="a" x 65537;substr($s,65536,1)="Z"; print length($s),":",index($s,"Z"),":",substr($s,65536,1);'],
 ['wide-vec','my $s="";vec($s,65536,8)=255;print length($s),":",vec($s,65536,8);'],
 ['pack-width','print join(":",unpack("nvc",pack("nvc",65535,65535,-1)));'],

 ['mixed-precision','print 9223372036854775807+1.0,":",18446744073709551615-1.0,":",9007199254740993==9007199254740992.0?1:0;'],
 ['bits','print 1<<63,":",-1>>1,":",~0,":",65536|3,":",1<<-1;'],
 ['bit-coercion','my $a="12";my $b=$a+0;print $a&"8";'],
 ['string-inc','my $a="009";my $b="zz";my $c="a9";print $a++,":",$a,":",++$b,":",++$c;'],
 ['numeric-seen','my $a="a9";my $n=$a+0;print ++$a;'],
 ['format64','print sprintf("%d:%u:%x:%o:%b",-9223372036854775807,-1,18446744073709551615,65536,1<<63);'],
 ['range64','print join(":",32766..32770),"/",join(":",1000000000000..1000000000002);'],
 ['sort64','my @a=(65536,1.5,-90000,2);print join(":",sort {$a<=>$b} @a);'],
 ['position-fraction','my @a=(11,22,33);my $s="abcdef";print $a[1.8],":",substr($s,2.9,2.1),":",index($s,"c",1.5);'],

 ['division','print 5/3, ":", -5/3;'],
 ['wide-add','print 32767+1, ":",65536+2;'],
 ['mixed','my $x="12"; print $x+3, ":", $x;'],
 ['literal','print 1.5+2, ":",.25, ":",1e2;'],
 ['wide-literal','print 9223372036854775807, ":",18446744073709551615;'],
 ['promotion','print 9223372036854775807+1, ":",18446744073709551615+1;'],
 ['runtime','my $a=32767;my $b=1; print $a+$b,":",$a*$a,":",$a/3;'],
 ['float-runtime','my $a=1.5;print $a*2,":",$a/2,":",$a-4;'],
 ['increment','my $a=32767;print $a++,":",++$a,":",--$a;'],
 ['float-increment','my $a=1.5;print $a++,":",++$a;'],
 ['compare','print 65536>32767?1:0, ":",1.5<2?1:0, ":",-1.5<0?1:0;'],
 ['truth','my $a=65536;my $b=0.0;print $a?1:0,":",$b?1:0;'],
 ['bases','print 0xff,":",0x10000,":",0777,":",0b101,":",0o100000;'],
 ['large-base','print 0xffffffffffffffff,":",0x10000000000000000;'],
 ['decimal-zero','print 0.9,":",0.125,":",0e100;'],
 ['small-folds','print 2+3*4,":",32767*32767,":",-32768/-1;'],
 ['wide-folds','print 1000000*1000000,":",1000000000000/3;'],
 ['runtime-zero','my $n=0;eval {print 1/$n};print $@;'],
 ['float-sub','sub f { 1.5 }; print f()+2;'],
 ['eval','print eval "32767+1",":",eval "1.5+2";'],
];
for(const [name,code]of cases)test('M39 numeric integration '+name,async()=>{
 const ref=reference(name,code);assert.equal(ref.status,0,ref.stderr);
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:250_000_000});const r=run(x);
 assert.equal(r.status,'normal',JSON.stringify({stderr:r.stderr,exit:r.exitCode,phase:r.phase,t:r.tstates}));
 assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
