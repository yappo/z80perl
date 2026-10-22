import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m40/reference.mjs';
const cases=[
 ['scalar-ref','BEGIN {$^H|=2} my $r="x";print $$r;'],
 ['array-ref','BEGIN {$^H|=2} my $r="x";print @$r;'],
 ['hash-ref','BEGIN {$^H|=2} my $r="x";print %$r;'],
 ['code-ref','BEGIN {$^H|=2} my $r="f";$r->();'],
 ['hard-ref','BEGIN {$^H|=2} my $x=7;my $r=\\$x;print $$r;'],
 ['undeclared','BEGIN {$^H|=1024} $foo=1;'],
 ['local-is-not-declaration','BEGIN {$^H|=1024} local $foo=1;'],
 ['declared','BEGIN {$^H|=1024} my $x=3;our $y=4;print $x+$y;'],
 ['qualified','BEGIN {$^H|=1024} $P::x=3;print $P::x;'],
 ['special','BEGIN {$^H|=1024} $a=2;$b=3;$_=4;print $a+$b+$_;'],
 ['inner-off','BEGIN {$^H|=1024} {BEGIN {$^H&=~1024} $x=3;} print $main::x;'],
 ['restore','BEGIN {$^H|=1024} {BEGIN {$^H&=~1024} $x=3;} $y=4;'],
 ['bareword','BEGIN {$^H|=512} my $x=zebra;print $x;'],
 ['bareword-off','my $x=zebra;print $x;'],
 ['keys','BEGIN {$^H|=512} my %h=(zebra=>7);print $h{zebra};'],
 ['sub-name','BEGIN {$^H|=512} sub zebra {7} my $x=zebra;print $x;'],
];
for(const [name,code] of cases)test('M40 strict '+name,async()=>{
 const ref=reference('m40-strict-'+name,code);
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:100_000_000});const r=run(x);
 assert.equal(r.status,ref.status?'abnormal':'normal',JSON.stringify({error:r.stderr,exit:r.exitCode}));assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
