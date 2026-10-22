import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m40/reference.mjs';
const cases=[
 ['hash-scalar-ref-after-replace','sub f {my @c=caller(0);print $c[10]->{x},":";}BEGIN {%^H=(x=>7);our $r=\\$^H{x};}f();BEGIN {$$r=8;}f();'],
 ['hash-reference-value','BEGIN {$^H{x}=[];$^H{n}=1.25;$^H{i}=4294967296;}sub f {my @c=caller(0);print ref($c[10]->{x}),":",substr($c[10]->{x},0,6),":",$c[10]->{n},":",$c[10]->{i};}f();'],
 ['hash-local','BEGIN {$^H{x}=7;{local %^H=(x=>8);print $^H{x},":";}print $^H{x};}'],
 ['scalar-local','BEGIN {$^H=4;{local $^H=8;print $^H,":";}print $^H;}'],
 ['hash-bit-clear','BEGIN {$^H{x}=7;$^H &=~131072;}{BEGIN {$^H{x}=8;}}BEGIN {print exists($^H{x})?$^H{x}:"none";}'],
 ['refs-undefined','BEGIN {$^H|=2;}my $r;print $$r;'],
 ['refs-long','BEGIN {$^H|=2;}my $r="abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";print $$r;'],
 ['refs-eval','BEGIN {$^H|=2;}eval {my $r="x";print $$r;};print $@;'],
 ['refs-coderef','BEGIN {$^H|=2;}sub f {7}my $r=\\&{"f"};print $r->();'],
 ['refs-ampersand','BEGIN {$^H|=2;}sub f {7}my $r="f";print &$r;'],
 ['vars-array','BEGIN {$^H|=1024;}@foo=(1);'],
 ['vars-hash','BEGIN {$^H|=1024;}$foo{x}=1;'],
 ['vars-our-scope','BEGIN {$^H|=1024;}{our $x=1;}$x=2;'],
 ['subs-quoted-key','BEGIN {$^H|=512;}my $h={word=>3};print $h->{word};'],
];
for(const [name,code]of cases)test('M40 edge '+name,async()=>{
 const ref=reference('edge-'+name,code);
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:150_000_000});const r=run(x);
 assert.equal(r.status,ref.status?'abnormal':'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
