import test from 'node:test';
import {fixture,add,pause,owners,release} from './fixture.mjs';
for(const [name,code]of [
 ['multiple-errors','eval q{sub f($){1}f();f(1,2);};print length($@)>0?1:0;'],
 ['list-parentheses','my @a=(1,2,3);my @b=map($_+1,@a);print join(":",grep($_>2,@b));'],
 ['stash-constant','BEGIN {$P::{C}=\\7} my $r=\\&P::C;print $r->();'],
 ['stash-ref-constant','BEGIN {my $x;$P::{C}=\\\\$x} print ref(P::C());'],
 ['stash-delete','BEGIN {$P::{C}=\\7}my $r=\\&P::C;delete $P::{C};print $r->();'],
 ['stash-whole','BEGIN {$P::{C}=\\7}%P::=(D=>\\8);print eval q{P::D()};'],

 ['array-length','my @a=(1,2,3);my $r=\\$#a;$$r=0;print @a;'],
 ['weak-length','my $r;{my @a=(7);$r=\\$#a;}$$r=3;print defined($$r)?1:0;'],
 ['debugger-args','sub f {shift;package DB;my @c=caller;print @DB::args;}my $x=7;f($x,8);'],
 ['debugger-dead-write','sub f {package DB;my @c=caller}{my $x=7;f($x)}$DB::args[0]=8;'],
 ['errno-local','$!=2;my $r=\\$!;{local $!=13;print $$r;}print $!;'],
 ['errno-long-message','$!=84;print $!;$!=-2147483648;print $!;'],
 ['reference-expressions','my $x=7;my $r=\\do {$x};$$r=8;my $s=\\eval q{$x};print $$s;'],
 ['seed-warning','my $x="bad";$SIG{__WARN__}=sub {$x=3;print "W";};print srand($x),rand();'],
 ['seed-warning-die','my $x="bad";$SIG{__WARN__}=sub {die "X\\n"};eval {srand($x)};print $@;'],
 ['random','srand(42);print rand(),rand();'],
 ['warning-mutation','BEGIN {${^WARNING_BITS}=pack("H*","0000000400000000000004");}my $x="bad";$SIG{__WARN__}=sub {$x=7};print $x+1;'],
 ['warning-exception','BEGIN {${^WARNING_BITS}=pack("H*","0000000400000000000004");}my $x="bad";$SIG{__WARN__}=sub {die "X\\n"};eval {$x+1};print $@;'],
 ['fragment-require','BEGIN {eval {require "absent.pm"};print "ok";}'],
 ['prototype','sub f($){print $_[0]}my @a=(1,2);f(@a);'],
 ['quoted-elements','my @a=(7);my %h=(x=>8);print "$a[0]:$h{x}";'],
 ['nested-quote','my %h=(x=>7);my @a=("x");print "$h{qq{$a[0]}}";'],
 ['eval-quote-error','eval q{my @a;print "$a[0+]";};print length($@)>0?1:0;'],
 ['eval-prototype-error','eval q{sub f($){1}f();};print length($@)>0?1:0;'],
])test('M42 reclaims all records '+name,()=>{
 const f=fixture([code],add+'\nlive:\nNOP',{pages:256,maxTstates:220_000_000});pause(f);owners(f);release(f);
});
