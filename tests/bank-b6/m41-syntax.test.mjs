import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m41/reference.mjs';
const cases=[
 ["named-glob-strict",'BEGIN {$^H|=2;}*f=sub {7};print f();'],
 ["dynamic-glob-strict",'BEGIN {$^H|=2;}my $n="f";eval {*{$n}=sub {7};};print $@;'],
 ['delete-hash-slice','my %h=(a=>1,b=>2);my @x=delete @h{qw(a missing b)};print join(":",@x),";",scalar keys %h;'],
 ['delete-package-slice','sub A::f {7} sub A::g {8} delete @A::{qw(f g)};print defined(&A::f)?1:0,defined(&A::g)?1:0;'],
 ['if-scope' ,'my $x=9;if(my $x=2){print $x;}else{print $x;}print $x;'],
 ['elsif','my $x=9;if(my $x=0){print "bad";}elsif(my $y=3){print $x,":",$y;}else{print $x,$y;}print $x;'],
 ['while','my @a=(1,2,0);while(my $x=shift @a){print $x;}print defined($x)?1:0;'],
 ['closure','my $r;if(my $x=7){$r=sub {$x};}print $r->();'],
 ['warn-expression','sub f {return warn "message\\n";} print f();'],
 ['glob-lastfh','sub f {my $s=sprintf "%s",*${^LAST_FH}{NAME} if $. && ${^LAST_FH};}print 1;'],
];
for(const [name,code]of cases)test('M41 required syntax '+name,async()=>{
 const ref=reference(name,code);assert.equal(ref.status,0,ref.stderr);
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200_000_000});const r=run(x);
 assert.equal(r.status,'normal',JSON.stringify({err:r.stderr,exit:r.exitCode,t:r.tstates}));assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
