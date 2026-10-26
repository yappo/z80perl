import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m42/reference.mjs';
function at(m,label){const c=m.cpu.getState();return !c.queueDepth&&c.registers.pc===s[label]&&m.memory.locate(s[label]).page===image.kernel.symbolPages[label]+((s[label]>>>12)-2);}
for(const [name,code,label]of [
 ['freed-list-hook','BEGIN {${^WARNING_BITS}=pack("H*","00000001");}my $r;{my @a=(7);$r=\\$#a;}my $x=1;$SIG{__WARN__}=sub{print "W"};($x,$$r)=(2,3);print $x;','ALAST42_RESTORE_WARNING'],
 ['prototype-diagnostics','eval q{sub f($){1}f();f(1,2);};print $@;','PROTOTYPE42_LIST_NEXT'],
 ['code-roots','my $f=eval q{sub {my $n=7;sub {$n+1}}};my $g=$f->();print $g->();','CODE42_FUNCTION_WALK'],
 ['cv-roots','sub f {7}print f();','CODE42_CV_ROOTS'],
 ['compiled-local','$P::x=7;delete $P::{x};{local $P::x=8;print $P::x;}print $P::x;','LOCAL42_BOUND_INSTALL'],
 ['package-route','package A;our $x=2;package B;our $x=7;package main;*A::=*B::;my $n="A::x";print $$n;','PACKAGE42_ROUTE'],
 ['list-parentheses','my @a=(1,2,3);my @b=map($_+1,@a);print join(":",grep($_>2,@b));','SEMANTIC42_LIST_CALL'],
 ['stash-name','BEGIN {$P::{C}=\\7}print P::C();','STASH42_ALLOCATE_KEY'],
 ['stash-expand','BEGIN {$P::{C}=\\7}my $r=\\&P::C;print $r->();','STASH42_CREATE_GLOB'],
 ['stash-reference-constant','BEGIN {my $x;$P::{C}=\\\\$x}print ref(P::C());','STASH42_FILL_METADATA'],

 ['seed-warning','my $x="bad";$SIG{__WARN__}=sub {$x=3;srand(42);print "W";};print srand($x),":",rand();','RANDOM42_HOOK_RESUME'],
 ['random-state','srand(42);print rand(),":",rand();','RANDOM42_NEXT'],
 ['errno-local','$!=2;{local $!=13;print $!;}print 0+$!;','ERRNO42_READ'],
 ['errno-long-message','$!=84;print $!,":",0+$!;','ERRNO42_BUFFER'],
 ['errno-unknown-message','$!=-2147483648;print $!,":",0+$!;','ERRNO42_BUFFER'],
 ['reference-eval','my $x=7;my $r=\\eval q{$x};$$r=8;print $x,":",$$r;','EVAL38_COMPLETE'],
 ['qw-delimiter','my @a=qw/a\\/b c/;print join(":",@a);','QUOTE32_QW_SCAN'],
 ['array-last','my @a=(1,2,3);$#a=0;print @a;','ALAST42_SHRINK'],
 ['db-arguments','sub f {shift;package DB;my @c=caller;print join(":",@DB::args)}my $x=7;f($x,8);','CALLER42_DBARGS'],
 ['warning-conversion','BEGIN {${^WARNING_BITS}=pack("H*","0000000400000000000004");}my $x="bad";$SIG{__WARN__}=sub {$x=7};print $x+1;','WARNING42_SAVE'],
 ['fragment-require','BEGIN {eval {require "absent.pm"};print "ok";}','EXCEPTION32_MODULE_CATCH'],
 ['prototype-parse','sub f ($){print $_[0]}f(7);','SEMANTIC32_SCALAR_PROTOTYPE'],
 ['prototype-call','sub f ($){print $_[0]}my @a=(1,2);f(@a);','PROTOTYPE42_ARGUMENTS'],
 ['quoted-element','my @a=(7);print qq{$a[0]};','QUOTE42_RESTORE'],
 ['quoted-nested-element','my %h=(x=>7);my @a=("x");print qq{$h{qq{$a[0]}}};','QUOTE42_PUSH'],
 ['prototype-eval','my $f=eval q{sub ($){7}};print $f->();','EVAL38_COMPLETE'],
])test('M42 save/restore '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:220_000_000});a.start();
 a.machine.advance(220_000_000,m=>at(m,label));assert.equal(a.machine.done,false,label);assert.ok(at(a.machine,label),"Did not reach "+label);a.pause();
 const b=await ExecutionSession.restore(metadata,imageText,await a.save());const r=run(a),q=run(b),ref=reference('save-'+name,code);
 assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.equal(q.tstates,r.tstates);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
