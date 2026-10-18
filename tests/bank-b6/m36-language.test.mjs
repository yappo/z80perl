import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference,patterns,patternCase} from '../../tools/m36/reference.mjs';
const cases=[
 ['arithmetic-with-regex','my $x=12;$x*=2;$x/=3;print $x,":",6*2,":",12/3,":",undef//7,":","abc" =~ /b/?1:0;'],
 ['regex-reference','my $r=qr/a/i;print ref($r),":",$r;'],
 ['regex-print-all-flags','my $r=qr/a/msix;print $r;'],
 ['regex-interpolation','my $r=qr/a/i;print "Ab" =~ /${r}b/?1:0;'],
 ['regex-copy','my $r=qr/a/;my $s=$r;$r=undef;print "cat" =~ $s?1:0;'],
 ['plain-reference','my $r=[];print ref($r),":",defined($r)?1:0;'],
 ['operator-precedence','print !"a" =~ /b/?1:0;'],

 ['dynamic','my $s="abc";my $p="b";print $s =~ $p?1:0,":",$s !~ "z"?1:0;'],
 ['literal','print "abc" =~ /b/?1:0;'],
 ['implicit','$_="abc";print /b/?1:0;'],
 ['bind-parenthesized','$_="x";print "abc" =~ (/b/)?1:0;'],
 ['delimiter','print "abc" =~ m{b}?1:0,"abc" =~ m#b#?1:0,"abc" =~ m:b:?1:0;'],
 ['interpolation','my $p="b";print "abc" =~ /$p/?1:0;'],
 ['division','my $x=12;print $x / 3,":",12 / 3,":",undef // 7;'],
 ...patterns.filter(([n])=>n!=='nul').map(([name,p,t,m])=>['pattern-'+name,patternCase(p,t,m)]),
];
for(const [name,code] of cases)test('M36 language '+name,async()=>{
 const ref=reference('language-'+name,code);assert.equal(ref.status,0,ref.stderr);
 const session=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200_000_000});const r=run(session);
 assert.equal(r.status,'normal',JSON.stringify({stderr:r.stderr,phase:r.phase,exit:r.exitCode}));assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(session.memory,s,{machineRoots:true}).problems,[]);
});
