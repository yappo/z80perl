import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m42/reference.mjs';
const cases=[
 ['arrow-chain','my $a={x=>[7,{y=>8}]};print $a->{x}[0],$a->{x}[1]{y};$a->{x}[1]{y}=9;print $a->{x}[1]{y};'],
 ['named-chain','my @a=({x=>[7]});my %h=(x=>[8]);print $a[0]{x}[0],$h{x}[0];'],
 ['array-slice','my $a=[1,2,3];@$a[0,2]=(7,8);print join(",",@$a);'],
 ['hash-slice','my $h={};my @k=("a","b");@$h{@k}=(7,8);print @$h{@k};'],
 ['braced-slices','my $a=[1,2];my $h={x=>3};@{$a}[1]=(7);@{$h}{"x"}=(8);print $a->[1],$h->{x};'],
 ['slice-args','sub f {$_[0]=9}my $h={x=>7};f(@$h{"x"});print $h->{x};'],
 ['shrink','my @a=(1,2,3);$#a=0;print scalar @a,":",join(",",@a);'],
 ['grow','my @a=(7);$#a=3;print scalar @a,":",defined($a[3])?1:0,":",$a[0];'],
 ['updates','my @a=(1);print $#a++,":",$#a,":",--$#a,":",scalar @a;'],
 ['negative','my @a=(1,2);$#a=-7;--$#a;print $#a,":",scalar @a;'],
 ['argument','sub f {$_[0]=0}my @a=(1,2,3);f($#a);print scalar @a;'],
 ['reference','my @a=(1,2);my $r=\\$#a;print ref($r),":";$$r=0;print scalar @a,":",$$r;'],
 ['identity','my @a;print \\$#a == \\$#a ? 1:0;'],
 ['local','my @a=(1,2,3);{local $#a;print scalar @a;local $#a=0;print scalar @a}print scalar @a;'],
 ['weak','my $r;{my @a=(1,2);$r=\\$#a;}print defined($$r)?1:0;$$r=4;print defined($$r)?1:0;'],
 ['indirect','my $r=[1,2,3];$#$r=0;print $#$r,":",scalar @$r;$#{$r}++;print scalar @$r;'],
 ['temporary','my $r=\\$#{[1,2]};print defined($$r)?1:0;'],
 ['element-reference','my @a=(1,2);my $r=\\$a[1];$#a=0;print $$r;'],
 ['destructor','our $s="";sub X::DESTROY {$s.="x"}my @a=(bless({},"X"),bless({},"X"));$#a=-1;print $s;'],
 ['numeric','my @a=(1,2,3);$#a="1.9";print scalar @a;$#a=undef;print scalar @a;'],
 ['page-boundary','my @a=(7);$#a=1100;$a[1100]=8;print scalar @a,":",$a[1100];$#a=0;print ":",scalar @a;'],
];
for(const [name,code]of cases)test('M42 collection '+name,async()=>{
 const ref=reference('collection-'+name,code);assert.equal(ref.status,0,ref.stderr);
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:250_000_000});const r=run(x);
 assert.equal(r.status,'normal',JSON.stringify({stderr:r.stderr,status:r.status,exit:r.exitCode}));assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
