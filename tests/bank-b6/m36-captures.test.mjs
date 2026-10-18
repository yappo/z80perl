import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m36/reference.mjs';
export const cases=[
 ['number-at-eof','"a" =~ /(a)/;print $1'],
 ['number-260','"" =~ /'+'()'.repeat(259)+'(x?)/;print defined($260)?"yes":"no",":",$260;'],
 ['grep-scope','"a" =~ /(a)/;my @a=grep /^(b)/,("bob","ann","bill");print join(":",@a),":",$1;'],
 ['map-expression','"a" =~ /(a)/;my @a=map /(.)(.)/,("bob","ann");print join(":",@a),":",$1;'],
 ['nested-grep','my @a=grep m{^[/!:]},grep /./,("",":all","/foo/","bad");print join(":",@a);'],
 ['map-scope','"a" =~ /(a)/;my @a=map {/(.)/;$1} ("bob","ann");print join(":",@a),":",$1;'],
 ['package-prototype','package A;sub f() {print 1}sub f{2}print f();'],
 ['regexp-method','my $r=qr/a/;print $r->isa("Regexp")?1:0,$r->isa("UNIVERSAL")?1:0;'],
 ['regexp-identity','sub f{qr/a/}my $a=f();my $b=f();bless $a,"A";print ref($a),":",ref($b);'],
 ['regexp-destroy','package Regexp;sub DESTROY{print "D"}package main;{my $r=qr/a/}print "E";'],
 ['local','"a" =~ /(a)/;{local $1;print $1}print $1;'],
 ['local-write','"a" =~ /(a)/;eval{local $1="x"};print $@;'],
 ['array-copy','"a" =~ /(a)/;my @a=($1);"b" =~ /(b)/;print $a[0];'],
 ['argument-write','sub f{$_[0]="x"}"a" =~ /(a)/;eval{f($1)};print $@;'],
 ['many','"abcdefghij" =~ /(a)(b)(c)(d)(e)(f)(g)(h)(i)(j)/;print $10,":",$1;'],
 ['numbered','"abc" =~ /(a)(b)/;print $1,":",$2,":",defined($3)?1:0;'],
 ['unmatched','"b" =~ /(a)|(b)/;print defined($1)?1:0,":",$2;'],
 ['failed-keeps','"a" =~ /(a)/;"b" =~ /(z)/;print $1;'],
 ['no-capture-clears','"a" =~ /(a)/;"b" =~ /b/;print defined($1)?1:0;'],
 ['empty-reuse','"a" =~ /(a)/;print "b" =~ //?1:0,":",$1;'],
 ['empty-qr-reuse','"a" =~ /(a)/;my $r=qr//;print "b" =~ $r?1:0,":",$1;'],
 ['scope','"a" =~ /(a)/;{"b" =~ /(b)/;print $1}print $1;'],
 ['subroutine','sub f{"b" =~ /(b)/;return $1}"a" =~ /(a)/;print f(),":",$1;'],
 ['exception','"a" =~ /(a)/;eval{"b" =~ /(b)/;die "x\n"};print $1,":",$@;'],
 ['reference','"a" =~ /(a)/;my $r=\\$1;"b" =~ /(b)/;print $$r;'],
 ['copy','"a" =~ /(a)/;my $x=$1;"b" =~ /(b)/;print $x,":",$1;'],
 ['interpolate','"a" =~ /(a)/;print "x${1}y",":";print "a" =~ /$1/?1:0;'],
 ['single-quoted','my $a="b";print "b" =~ m\'$a\'?1:0;'],
 ['package','package A;"a" =~ /(a)/;print $1;package main;print $1;'],
 ['dynamic-name','"a" =~ /(a)/;my $n="1";print $$n;'],
 ['readonly','eval{$1="x"};print $@;'],
 ['readonly-reference','"a" =~ /(a)/;my $r=\\$1;eval{$$r="x"};print $@;'],
 ['readonly-dynamic','my $n="1";eval{$$n="x"};print $@;'],
 ['large-number','print defined($4294967295)?1:0;eval{$999999999999="x"};print $@;'],
 ['destructor','package A;sub DESTROY{print $1;"b" =~ /(b)/;print $1}package main;"a" =~ /(a)/;{my $x=bless {},"A"}print $1;'],
];
for(const [name,code] of cases)test('M36 captures '+name,async()=>{
 const ref=reference('capture-'+name,code);assert.equal(ref.status,0,ref.stderr);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200_000_000});const r=run(a);
 assert.equal(r.status,'normal',JSON.stringify({stderr:r.stderr,exit:r.exitCode}));assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
