import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m38/reference.mjs';
const cases=[
 ['prefix-value',String.raw`my $n=0;my $s='aa';$s =~ s/a/++$n/ge;print $s;`],
 ['changed-string',String.raw`my $v='';my $s='aa';$s =~ s/a/($v.='X')/ge;print $s;`],
 ['escaped-division',String.raw`my $s='a';$s =~ s/a/6\/2/e;print $s;`],
 ['escaped-single',String.raw`my $s='a';$s =~ s/a/'\/'/e;print $s;`],
 ['eee',String.raw`my $s='a';$s =~ s/a/q{'2+3'}/eee;print $s;`],
 ['escaped-delimiter',String.raw`my $s='a';$s =~ s/a/"\/"/e;print $s;`],
 ['copy',String.raw`my $s='a';my $r=$s =~ s/a/'X'/er;print $s,":",$r;`],
 ['syntax-error',String.raw`eval q{my $s='b';$s =~ s/a/2+/e};print length($@)>0?1:0;`],
 ['literal',String.raw`my $s='aba';print(($s =~ s/a/'X'/e),":",$s);`],
 ['capture',String.raw`my $s='aba';$s =~ s/(a)/$1.$1/ge;print $s;`],
 ['lexical',String.raw`my $i=2;my $s='aaa';$s =~ s/a/$i++/ge;print $s,":",$i;`],
 ['block',String.raw`my $s='a';$s =~ s{a}{my $x=4;$x+2}e;print $s;`],
 ['none',String.raw`my $i=0;my $s='b';$s =~ s/a/$i++/e;print $i,":",$s;`],
 ['ee',String.raw`my $i=4;my $s='aa';$s =~ s/a/'$i++'/gee;print $s,":",$i;`],
 ['single-delimiter',String.raw`my $s='a';$s =~ s'a'2+3'e;print $s;`],
 ['nested',String.raw`my $s='aa';$s =~ s{a}{my $x='b';$x =~ s/b/'X'/e;$x}ge;print $s;`],
 ['die',String.raw`my $s='a';eval{$s =~ s/a/die "x\n"/e};print $@;`],
 ['return',String.raw`sub f{my $s='a';$s =~ s/a/return 7/e;return 9}print f();`],
 ['scalar-context',String.raw`my $s='a';$s =~ s/a/wantarray ? 'L' : defined(wantarray) ? 'S' : 'V'/e;print $s;`],
];
for(const [name,code] of cases)test('M38 replacement '+name,async()=>{
 const ref=reference('replacement-'+name,code);assert.equal(ref.status,0,ref.stderr);
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:100_000_000});const r=run(x);
 assert.equal(r.status,'normal',JSON.stringify({stderr:r.stderr.slice(0,500),phase:r.phase,exit:r.exitCode}));assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
