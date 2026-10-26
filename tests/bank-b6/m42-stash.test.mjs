import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m42/reference.mjs';
const cases=[
 ['constant-ref-cycle','BEGIN {our $x;$x=\\$x;$P::{C}=\\$x}print ref(P::C());$x=undef;'],
 ['constant-ref-tail-cycle','BEGIN {our ($x,$y);$x=\\$y;$y=\\$x;my $tail=\\$x;$P::{C}=\\$tail}print ref(P::C());$x=undef;$y=undef;'],
 ['hash-glob-warning','BEGIN {${^WARNING_BITS}=pack("H*","000000004000000040");}sub P::f {7}$P::{f}=sub{8};print P::f();'],
 ['hash-constant-warning','BEGIN {$P::{C}=\\7}my $r=\\&P::C;$P::{C}=sub{8};print $r->(),":",&P::C();'],

 ['changed-value-after-fold','BEGIN {$P::{C}=\\7} $P::{C}=\\8;print P::C(),":",eval q{P::C()};'],
 ['whole-stash','BEGIN {$P::{C}=\\7} %P::=(D=>\\8);print eval q{P::D()},":",eval q{defined &P::C?1:0};'],
 ['tail-constant','BEGIN {$P::{C}=\\7} sub f {goto &P::C}print f();'],
 ['compiled-redefinition','BEGIN {$P::{C}=\\7} sub P::C (){8}print P::C();'],

 ['constant','BEGIN {$P::{C}=\\7} print P::C();'],
 ['bare-strict','BEGIN {$^H|=512;$P::{C}=\\7} package P;print C;'],
 ['reference','BEGIN {my $x;$P::{C}=\\\\$x} package P;print ref(C),":",defined(${+C})?1:0;'],
 ['code','BEGIN {$P::{f}=sub {7}}print P::f();'],
 ['replace-before-parse','BEGIN {$P::{C}=\\7;$P::{C}=\\8} print P::C();'],
 ['raw-constant','BEGIN {$P::{C}=\\7} print ref($P::{C}),":",P::C(),":",ref($P::{C});'],
 ['raw-code','BEGIN {$P::{f}=sub{7}} print ref($P::{f}),":",P::f(),":",ref($P::{f});'],
 ['code-arguments','BEGIN {$P::{f}=sub{$_[0]+1}} print P::f(8);'],
 ['code-prototype','BEGIN {$P::{f}=sub($){$_[0]}}my @a=(4,5);print P::f(@a);'],
 ['constant-reference-call','BEGIN {$P::{C}=\\7} my $r=\\&P::C; print $r->(),":",&P::C();'],
 ['delete-before-parse','BEGIN {$P::{C}=\\7;delete $P::{C}} eval {P::C()};print $@;'],
 ['delete-code','BEGIN {$P::{f}=sub{7}}print P::f();delete $P::{f};eval q{P::f()};print $@;'],
 ['delete-then-replace','BEGIN {$P::{f}=sub{7};delete $P::{f};$P::{f}=sub{8}}print P::f();'],
 ['existing-glob-scalar','sub P::f {3} BEGIN{$P::{f}=\\7} print P::f(),":",$P::f;'],
 ['eval-constant','BEGIN {$P::{C}=\\7} print eval q{P::C()};'],
 ['method','BEGIN {$P::{f}=sub{$_[1]+1}}print P->f(8);'],
 ['local-glob','BEGIN {$P::{f}=sub{7}} {local *P::f=sub{8};print P::f()}print P::f();'],
 ['redefinition','BEGIN {$P::{C}=\\7} *P::C=sub{8};print P::C(),":",&P::C();'],
];
for(const [name,code]of cases)test('M42 stash '+name,async()=>{
 const ref=reference('stash-'+name,code);
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:220_000_000});const r=run(x);
 assert.equal(r.status,ref.status?'abnormal':'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});

test('M42 stash published by a required module',async()=>{
 const code='use Maker;print Maker::C(),":",Maker::f(8);';
 const body='package Maker;BEGIN {$Maker::{C}=\\7;$Maker::{f}=sub {$_[0]+1}}sub import{}1;';
 const ref=reference('stash-module',code,{'lib/Maker.pm':body});
 const x=await ExecutionSession.create(metadata,imageText,[{...source(body,'lib/Maker.pm'),kind:'module'},source(code)],{maxTstates:220_000_000});const r=run(x);
 assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
