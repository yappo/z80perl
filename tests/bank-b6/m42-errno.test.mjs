import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m42/reference.mjs';
const cases=[
 ['all-messages','for my $n (0..107,108,1234,-1,2147483647,-2147483648) {$!=$n;print 0+$!,"|$!|",0+$^E,"|$^E|\\n"}'],
 ['package-strict','BEGIN {$^H|=1024}package P;$!=2;{local($!,$^E);$^E=13;print 0+$!,":",$!;}package main;print ":",0+$^E,":",$!;'],
 ['representations','for my $n (0,1,2,13,22,35,106,1234,-1) {$!=$n;print 0+$!,"|$!|",0+$^E,"|$^E|\\n"}'],
 ['copy',' $!=2;my $a=$!;$!=13;my $b=$!;print 0+$a,"|$a|",0+$b,"|$b|";'],
 ['local','$!=2;{local($!,$^E);print 0+$!;$!=13;print $^E}print 0+$!,":",$!;'],
 ['reference','$!=2;my $r=\\$!;{local $!=13;print $$r;$$r=22}print ":",0+$!;'],
 ['eval','$!=2;eval {local $!=13;die "X\\n"};print $@,0+$!,":",$!;'],
 ['subroutine','sub f {$_[0]=13}$!=2;f($!);print 0+$!,":",$!;'],
 ['numeric','$!=1.9;print 0+$!;$!="2";print 0+$!;$!=undef;print 0+$!;'],
 ['destructor','sub X::DESTROY {$!=13}$!=2;{my $x=bless {},"X"}print 0+$!,":",$!;'],
];
for(const [name,code]of cases)test('M42 errno '+name,async()=>{
 const ref=reference('errno-'+name,code);assert.equal(ref.status,0,ref.stderr);
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:name==='all-messages'?750_000_000:250_000_000});const r=run(x);
 assert.equal(r.status,'normal',JSON.stringify({stderr:r.stderr,status:r.status,exit:r.exitCode}));assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
