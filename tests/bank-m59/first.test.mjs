import test from 'node:test';
import assert from 'node:assert/strict';
import path from 'node:path';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const cases=[
 ['simple','print List::Util::first(sub {$_>2},1,2,3,4);'],
 ['none','print defined(List::Util::first(sub {0},1,2))?"Y":"N";print defined(List::Util::first(sub {1}))?"Y":"N";'],
 ['alias','my@a=(1,2,3);$_="outer";my$r=List::Util::first(sub {$_+=10;$_==12},@a);print $r,":",join(",",@a),":",$_;'],
 ['context','my@a=List::Util::first(sub {print defined(wantarray)?wantarray?"L":"S":"V";1},1,2);List::Util::first(sub {print defined(wantarray)?wantarray?"L":"S":"V";1},3);print ":",scalar @a;'],
 ['exception','$_="outer";eval {List::Util::first(sub {die "failed\\n"},1)};print $@,$_;'],
 ['nested','print List::Util::first(sub {my$x=$_;my$r=List::Util::first(sub {$_==$x},2,3);defined($r)},1,2,3);'],
 ['block','BEGIN {*first=\\&List::Util::first}print first {$_>2} 1,2,3;'],
 ['closure','my$n=3;my$f=sub {$_==$n};print List::Util::first($f,1,2,3);'],
 ['closure-amp','my$n=3;my$f=sub {$_==$n};print &List::Util::first($f,1,2,3);'],
 ['invalid-empty','for my$f (undef,[],"missing",3){eval{&List::Util::first($f)};print $@;}'],
 ['stub','sub pending;eval {&List::Util::first(\\&pending)};print $@;'],
 ['named','sub pred {$_==2}print &List::Util::first("pred",1,2,3);'],
 ['named-package','package A;sub pred {$_==2}print &List::Util::first("pred",1,2,3);'],
 ['shared-args','sub f {List::Util::first(sub {$_[0]++;push @_,"z";print scalar(@_),":",join(",",@_);1},7);print ":",join(",",@_)}my$a=3;f($a);print ":",$a;'],
 ['substr-alias','my$s="abc";print List::Util::first(sub {$_="X";1},substr($s,0,1)),":",$s;'],
 ['tied-element','package H;sub TIEHASH{bless {},$_[0]}sub STORE{$_[0]->{$_[1]}=$_[2]}sub FETCH{$_[0]->{$_[1]}}package main;my%h;tie %h,"H";$h{x}=2;print List::Util::first(sub {$_+=3;1},$h{x}),":",$h{x};'],
];
for(const[name,code]of cases)test('M59 List::Util::first '+name,async()=>{
 const p=reference('m59-first-'+name,'BEGIN {unshift @INC,'+JSON.stringify(path.resolve('build/m0/reference/perl-5.44.0/lib'))+'}use List::Util ();'+code);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000});
 const r=run(a);assert.equal(r.stdout,p.stdout,r.stderr);assert.equal(r.stderr,p.stderr);assert.equal(r.exitCode===0,p.status===0);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
