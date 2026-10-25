import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m42/reference.mjs';
const cases=[
 ['argument', 'sub f {print "$_[0]::$_[1]\\n"}f(7,8);'],
 ['array-expression', 'my @a=(3,4,5);my $i=0;print "x$a[$i+1]y$a[(2)]z";'],
 ['hash', 'my %h=(foo=>7,bar=>9);print "$h{foo}:$h{\'bar\'}";'],
 ['nested-index', 'my @a=(7,8);my @i=(1);print "$a[$i[0]]";'],
 ['nested-quote', 'my %h=(x=>7);my @a=("x");print "$h{qq{$a[0]}}!";'],
 ['quote-index', 'my %h=("[x]"=>9);print "$h{q([x])}";'],
 ['paired-quote', 'my @a=(7);print qq{before($a[0])after};'],
 ['replacement', 'my @a=("Y");my $s="xx";$s =~ s/x/$a[0]/g;print $s;'],
 ['replacement-eval', 'my @a=("Y");my $s="x";$s =~ s/x/"$a[0]"/e;print $s;'],
 ['nested-eval', 'my @a=(7);print eval(q{"$a[0]"});print $@;'],
 ['escaped', 'my @a=(7);print "\\$a[0]:$a[0]\\[ok\\]";'],
];
for(const [name,code]of cases)test('M42 quoted element '+name,async()=>{
 const ref=reference('quote-'+name,code);assert.equal(ref.status,0,ref.stderr);
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:180_000_000});const r=run(x);
 assert.equal(r.status,'normal',JSON.stringify({stderr:r.stderr,status:r.status,exit:r.exitCode}));assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});

for(const code of ['my @a=("x");print "x" =~ /$a[0]/;', 'my $x="a";print "ab" =~ /$x[bc]/;'])test('M42 regex subscript ambiguity remains explicit',async()=>{
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:120_000_000});const r=run(x);
 assert.equal(r.status,'abnormal');assert.equal(r.exitCode,32);assert.match(r.stderr,/unsupported syntax/);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
