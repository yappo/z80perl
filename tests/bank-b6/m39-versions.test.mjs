import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m39/reference.mjs';
const cases=[
 ['version-width','my $v=version->new("1.2_3");print $v->normal(),":",$v->numify(),":",$v->{width},":",$v->{alpha};'],
 ['version-padded','my $v=version->new("v1.2");print scalar(@{$v->{version}}),":",$v->{version}->[2];'],
 ['version-default','print version->new(),":",version->new(undef)->normal();'],
 ['version-leading-dot','my $v=version->new(".1");print $v,":",$v->normal(),":",$v->numify();'],
 ['version-alpha','my $v=version->new("1.002_003");print $v,":",$v->normal(),":",$v->numify(),":",$v->{alpha};'],
 ['version-invalid','eval {version->new("-1")};print $@;eval {version->new("foo")};print $@;'],
 ['globals','print $],":",$^V,":",ref($^V),":",$^V->normal(),":",$^V->numify(),":",$^V->stringify();'],
 ['globals-quote','print "$]:$^V";'],
 ['version-object','my $v=version->new("1.2.3");print ref($v),":",$v,":",$v->normal(),":",$v->numify();'],
 ['version-object-compare','print $^V>v5.40.0?1:0,":",$^V==v5.44.0?1:0,":",$^V lt "v6.0.0"?1:0;'],
 ['version-fields','print $^V->{version}->[0],":",$^V->{version}->[1],":",$^V->{original},":",$^V->{qv};'],
 ['version-arithmetic','eval {my $n=0+$^V};print $@;'],
 ['globals-readonly','eval {$]=1};print $@;eval {$^V=1};print $@;'],

 ['use-v','use v5.6.0;print 7;'],
 ['require-v','require v5.44.0;print 7;'],
 ['require-v-future','eval {require v5.45.0};print $@;'],
 ['vstring','my $v=v5.44.0;print unpack("H*",$v);'],

 ['use-min','use 5.006;print 7;'],
 ['require-min','require 5.006;print 7;'],
 ['require-future','eval {require 5.045};print $@;'],
 ['no-future','no 6;print 7;'],
 ['no-current','no 5.044;print 7;'],
 ['method-decimal','package A;our $VERSION="1.20";package main;print A->VERSION(1.2);'],
 ['method-dotted','package A;our $VERSION="v1.20.3.4";package main;print A->VERSION("v1.20.3");'],
 ['method-group','package A;our $VERSION="1.002003";package main;print A->VERSION("v1.2.3");'],
 ['method-future','package A;our $VERSION="1.20";package main;eval {A->VERSION(1.21)};print $@;'],
];
for(const[name,code]of cases)test('M39 versions '+name,async()=>{
 const ref=reference('version-'+name,code),x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200_000_000});const r=run(x);
 assert.equal(r.status,ref.status===0?'normal':'abnormal',JSON.stringify({stderr:r.stderr,exit:r.exitCode,t:r.tstates}));
 assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});

for(const [name,code] of [
 ['module-version','use Foo 1.2;print "R";'],
 ['module-no-import','use Foo 1.2 ();print "R";'],
 ['module-import-args','use Foo 1.2 "tag";print "R";'],
 ['module-too-old','use Foo 1.3;print "R";'],
])test('M39 versions '+name,async()=>{
 const modules={'lib/Foo.pm':'package Foo;our $VERSION="1.2";sub import {print join(":", @_)}1;'};
 const ref=reference(name,code,modules),inputs=[source(code),...Object.entries(modules).map(([name,body])=>({...source(body,name),kind:'module'}))];
 const x=await ExecutionSession.create(metadata,imageText,inputs,{maxTstates:200_000_000});const r=run(x);
 assert.equal(r.status,ref.status===0?'normal':'abnormal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
