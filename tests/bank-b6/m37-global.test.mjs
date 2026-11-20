import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m37/reference.mjs';
const cases=[
 ['implicit-gc','$_="ab";/a/g; /z/gc;print pos;'],
 ['no-global-keeps-position','my $s="abc";pos($s)=1;$s =~ /z/;print pos($s);'],

 ['pos-read-evaluation','my $s="aba";pos($s)=1;print pos($s),":",($s =~ /a/g),":",pos($s);'],
 ['pos-argument','sub f{$_[0]=2}my $s="abc";f(pos($s));print pos($s);'],
 ['pos-reference','my $s="abc";my $p=\\pos($s);$$p=2;print $$p,":",pos($s);'],
 ['pos-iv-update','my $n=12;pos($n)=1;$n++;print defined(pos($n))?1:0;'],
 ['pos-numeric-bounds','my $n=123;pos($n)=-1;print pos($n),":";pos($n)=9;print pos($n),":",$n;'],
 ['pos-v-string','package P;our $VERSION=v1.2.3;pos($VERSION)=1;print P->VERSION,":",pos($VERSION);pos($VERSION)=undef;print ":",P->VERSION;'],
 ['match-v-string','package P;our $VERSION=v1.2.3;$VERSION =~ /()/g;print P->VERSION;$VERSION =~ /z/g;print ":",P->VERSION;'],
 ['pos-new-default','pos=0;print pos;'],
 ['global-new-default','print /()/g?1:0,":",pos;'],

 ['scalar','my $s="ababa";while($s =~ /a/g){print pos($s),":"} print defined(pos($s))?1:0;'],
 ['list','my $s="ab12cd34";my @a=($s =~ /([a-z]+)([0-9]+)/g); print join(":",@a),":",defined(pos($s))?1:0;'],
 ['whole','my $s="ab12cd34";print join(":",$s =~ /[0-9]+/g);'],
 ['empty-alternative','my $s="ab";while($s =~ /(|a)/g){print "[",$1,":",pos($s),"]"}'],
 ['lazy','my $s="ab";print join(":",$s =~ /.*?/g);'],
 ['gc','my $s="ab";$s =~ /a/g; $s =~ /z/gc; print pos($s),":";$s =~ /b/g;print pos($s);'],
 ['position-write','my $s="abcd";pos($s)=2;print pos($s),":";$s =~ /(.)/g;print $1,":",pos($s);'],
 ['negative-position','my $s="abcd";pos($s)=-1;print pos($s),":";pos($s)=-9;print pos($s),":";pos($s)=9;print pos($s);'],
 ['position-undef','my $s="abcd";pos($s)=2;pos($s)=undef;print defined(pos($s))?1:0;'],
 ['copy','my $s="abcd";$s =~ /a/g;my $t=$s;print pos($s),":",defined(pos($t))?1:0;'],
 ['assignment','my $s="abcd";$s =~ /a/g;$s=$s;print defined(pos($s))?1:0;'],
 ['substring','my $s="abcd";$s =~ /a/g;substr($s,1,1)="X";print defined(pos($s))?1:0;'],
 ['alias','sub f { $_[0] =~ /a/g } my $s="aba";f($s);print pos($s);'],
 ['array-element','my @a=("aba");$a[0] =~ /a/g;print pos($a[0]);'],
 ['implicit','$_="aba";while(/a/g){print pos,":"}'],
 ['g-anchor',String.raw`my $s="abc";pos($s)=1;print(($s =~ /\G(b)/)? $1:"N");print pos($s);`],
 ['g-list',String.raw`my $s="abc";print join(":",$s =~ /\G(.)/g);`],
 ['empty-reset','my $s="a";$s =~ /()/g;pos($s)=pos($s);$s =~ /()/g; print pos($s);'],
];
for(const [name,code] of cases)test('M37 global '+name,async()=>{
 const ref=reference('global-'+name,code);assert.equal(ref.status,0,ref.stderr);
 const session=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:150_000_000});const r=run(session);
 assert.equal(r.status,'normal',JSON.stringify({stderr:r.stderr,phase:r.phase,exit:r.exitCode}));assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(session.memory,s,{machineRoots:true}).problems,[]);
});
