import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m42/reference.mjs';
export const cases=[
 ['function-chr','sub f {my $x=65;chr($x)}print f();'],
 ['function-loop-control','sub f {my $n=0;while($n<3){$n++;next if $n==1;last if $n==3;print $n}}f();'],
 ['function-indirect-length','sub f {my $r=[7,8];print $#{$r};$#{$r}=0;print $#{$r}}f();'],
 ['eval-global-collections','my $f=eval q{our @a=(7,8);our %h=(x=>9);sub {print join(":",@a),":",scalar(%h),":",$a[0],":",$h{x},":",$#a}};delete $main::{a};delete $main::{h};$f->();$f=undef;'],
 ['eval-global-collection-references','my $f=eval q{our @a=(7,8);our %h=(x=>9);sub {my $a=\\@a;my $h=\\%h;print $a->[0],":",$h->{x}}};delete $main::{a};delete $main::{h};$f->();$f=undef;'],
 ['eval-global-slices','my $f=eval q{our @a=(7,8);our %h=(x=>9);sub {print @a[0,1],@h{"x"}}};delete $main::{a};delete $main::{h};$f->();$f=undef;'],
 ['caller-version','use 5.010;sub f {my @c=caller;print $c[0]}f();f();'],
 ['compiled-missing','my $x=7;$P::{C}=\\$x;eval {print P::C()};print $@;'],
 ['compiled-deleted','sub P::f {7}delete $P::{f};print P::f();eval q{P::f()};print $@;'],
 ['compiled-recreated','sub P::f {7}delete $P::{f};$P::{f}=sub {8};print P::f(),":",eval q{P::f()};'],
 ['variable-deleted','$P::x=7;delete $P::{x};print $P::x;my $n="P::x";print defined($$n)?1:0;'],
 ['glob-deleted','sub P::f {7}delete $P::{f};my $r=*P::f{CODE};print $r->();'],
 ['glob-alias','package A;our $x=2;package B;our $x=7;package main;*A::=*B::;my $r=*A::x{SCALAR};print $$r;'],
 ['stub-deleted','my $r=\\&P::f;delete $P::{f};eval {$r->()};print $@;'],
 ['stub-replaced','my $r=\\&P::f;delete $P::{f};$P::{f}=sub {8};eval {$r->()};print $@;'],
 ['stub-late','my $r=\\&P::f;*P::f=sub {7};print $r->();'],
 ['package-local','package A;our $x=2;package B;our $x=7;package main;my $n="A::x";{local *A::=*B::;print $$n;}print $$n;'],
 ['array-constant','BEGIN {my $a=[7,8];$P::{C}=\\$a}my $r=P::C();print ref($r),":",$r->[1];'],
 ['hash-constant','BEGIN {my $h={x=>7};$P::{C}=\\$h}my $r=P::C();print ref($r),":",$r->{x};'],
 ['code-constant','BEGIN {my $f=sub {$_[0]+1};$P::{C}=\\$f}my $r=P::C();print ref($r),":",$r->(7);'],
 ['collection-code-constant','BEGIN {my $a=[sub {$_[0]+1}];$P::{C}=\\$a}my $r=P::C();print $r->[0]->(7);'],
 ['mutable-direct-array','BEGIN {my $a=[7];$P::{C}=\\$a} print P::C()->[0];'],
 ['mutable-direct-hash','BEGIN {my $a={x=>7};$P::{C}=\\$a} print P::C()->{x};'],
 ['mutable-direct-scalar','BEGIN {my $x=7;my $a=\\$x;$P::{C}=\\$a} print ${+P::C()};'],
 ['readonly-reference','BEGIN {my $x=7;$P::{C}=\\\\$x} print ${+P::C()};'],
 ['mutable-braced-array','BEGIN {my $a=[7];$P::{C}=\\$a} print @{P::C()};'],
 ['mutable-parenthesized-array','BEGIN {my $a=[7];$P::{C}=\\$a} my $v=(P::C())->[0];print $v;'],
 ['mutable-constant-argument','BEGIN{my $x=7;$P::{C}=\\$x}sub f{$_[0]=8}f(P::C());print P::C();'],
 ['mutable-reference-argument','BEGIN{my $a=[7];$P::{C}=\\$a}sub f{$_[0]=[8]}f(P::C());my $r=P::C();print $r->[0];'],
 ['mutable-constant-coderef','BEGIN{my $x=7;$P::{C}=\\$x}my $c=\\&P::C;sub f{$_[0]=8}f($c->());print $c->();'],
 ['constant-mutated','BEGIN {my $a=[7];$P::{C}=\\$a}my $r=P::C();$r->[0]=8;my $s=P::C();print $s->[0];'],
 ['constant-replaced','BEGIN {my $a=[7];$P::{C}=\\$a}my $r=P::C();$P::{C}=\\[8];my $s=P::C();print $r->[0],":",$s->[0],":",eval q{my $t=P::C();$t->[0]};'],
 ['eval-escaped','my $f=eval q{BEGIN {my $a=[7];$Q::{C}=\\$a}sub {my $r=Q::C();$r->[0]}};print $f->();$f=undef;'],
 ['eval-child','my $f=eval q{sub {my $n=7;sub {$n+1}}};my $g=$f->();$f=undef;print $g->();$g=undef;'],
 ['eval-named','eval q{our $x=7;sub f {$x+1}};print f();'],
 ['local-deleted','$P::x=7;delete $P::{x};{local $P::x=8;print $P::x;}print $P::x;'],
 ['local-alias','package A;our $x=2;package B;our $x=7;package main;*A::=*B::;{local $A::x=8;print $A::x,$B::x;}print $A::x,$B::x;'],
 ['package-alias','package A;our $x=2;package B;our $x=7;package main;*A::=*B::;print $A::x;my $n="A::x";print $$n;'],
 ['package-nested','package A::N;our $x=2;package B::N;our $x=7;package main;*A::=*B::;print $A::N::x;my $n="A::N::x";print $$n;'],
 ['package-alias-write','package A;our $x=2;package B;our $x=7;package main;*A::=*B::;my $n="A::x";$$n=8;print $A::x,":",$B::x;'],
 ['package-alias-new','package A;package B;package main;*A::=*B::;my $n="A::fresh";$$n=8;my $m="B::fresh";print $$m;'],
 ['package-alias-eval','package A;our $x=2;package B;our $x=7;package main;*A::=*B::;print $A::x,":",eval q{$A::x};'],
];
for(const [name,code] of cases)test('M42 compiled ownership '+name,async()=>{
 const ref=reference('compiled-'+name,code);
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:300_000_000});const r=run(x);
 assert.equal(r.status,ref.status?'abnormal':'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
