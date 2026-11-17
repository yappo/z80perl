import test from 'node:test';import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const cases=[
 ['destroy','package A;sub DESTROY{print "D"}package main;my$r=bless {},"A";my$w=$r;builtin::weaken($w);$r=undef;print defined($w)?1:0;'],
 ['resurrect','our($w,$saved,$count);package A;sub DESTROY{if(++$main::count==1){$main::saved=$_[0];print defined($main::w)?1:0;}}package main;my$r=bless {},"A";$w=$r;builtin::weaken($w);$r=undef;print defined($w)?1:0;$saved=undef;print defined($w)?1:0;'],
 ['cycle','my$r={};$r->{self}=$r;builtin::weaken($r->{self});my$w=$r;builtin::weaken($w);$r=undef;print defined($w)?1:0;'],
 ['weak-owner-first','my$r=[];{my$w=$r;builtin::weaken($w)}print scalar(@$r);'],
 ['reassign','my$r=[];my$w=$r;builtin::weaken($w);$w=7;$r=undef;print $w;'],
 ['reweaken','my$r=[];my$w=$r;builtin::weaken($w);builtin::unweaken($w);builtin::weaken($w);$r=undef;print defined($w)?1:0;'],
 ['two-targets','my$a=[];my$b=[];my($x,$y,$z)=($a,$b,$a);builtin::weaken($x);builtin::weaken($y);builtin::weaken($z);$a=undef;print defined($x)?1:0,defined($y)?1:0,defined($z)?1:0;$b=undef;print defined($y)?1:0;'],
 ['closure','sub make{my$x=shift;return sub{$x}}my$r=make(7);my$w=$r;builtin::weaken($w);print $w->();$r=undef;print defined($w)?1:0;'],
 ['local','our$r=[];my$a=$r;builtin::weaken($r);{local$r=[];print builtin::is_weak($r)?1:0;}print builtin::is_weak($r)?1:0;$a=undef;print defined($r)?1:0;'],
 ['die','my$w;eval{my$r=[];$w=$r;builtin::weaken($w);die "x\\n"};print defined($w)?1:0,$@;'],
 ['warn-hook','BEGIN{${^WARNING_BITS}="U"x21;}$SIG{__WARN__}=sub{print "W:",$_[0]};my$r=[];my$w=$r;builtin::weaken($w);builtin::weaken($w);print "ok";'],
 ['warn-fatal','BEGIN{${^WARNING_BITS}="\\xff"x21;}my$r=[];my$w=$r;builtin::weaken($w);eval{builtin::weaken($w)};print $@;'],
 ['warn-die','BEGIN{${^WARNING_BITS}="U"x21;}$SIG{__WARN__}=sub{die "hook\\n"};my$r=[];my$w=$r;builtin::weaken($w);eval{builtin::weaken($w)};print $@;'],
 ['arity','for my$n(qw(blessed refaddr reftype weaken unweaken is_weak)){my$f=\\&{"builtin::$n"};eval{$f->()};print $@;eval{$f->(1,2)};print $@;}'],
];
for(const[name,code]of cases)test('M57 lifetime '+name,async()=>{
 const p=reference('m57-life-'+name,code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:350000000}),r=run(a);
 assert.equal(r.exitCode===0,p.status===0,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
