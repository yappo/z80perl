import fs from 'node:fs';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
export function reference(name,code){
 const cwd=path.resolve('build/m33/reference',name);fs.mkdirSync(cwd,{recursive:true});fs.writeFileSync(path.join(cwd,'case.pl'),code);
 const env=Object.fromEntries(Object.entries(process.env).filter(([k])=>!k.startsWith('PERL')));
 const r=spawnSync(path.resolve('build/m0/reference/perl-5.44.0/perl'),['case.pl'],{cwd,env,timeout:5000});if(r.error)throw r.error;return {status:r.status,stdout:r.stdout.toString(),stderr:r.stderr.toString(),stdoutBytes:[...r.stdout]};
}
export const cases=[
 ['scalar-symbol','our $x=4;my $n="x";print $$n;$$n=7;print $x;'],
 ['scalar-lexical','our $x=4;{my $x=8;my $n="x";print $$n;}'],
 ['scalar-local','our $x=4;sub f{my $n="x";print $$n}{local $x=9;f()}f();'],
 ['scalar-package','package A;our $x=6;my $n="x";print $$n;${"B::x"}=8;package B;print $x;'],
 ['scalar-reference','my $n="x";my $r=\\${$n};$$r=7;print $x,ref($r);'],
 ['array-symbol','our @a=(1,2);my $n="a";print @{$n};push @{$n},3;print @a;'],
 ['array-vivify','my $n="a";@{$n}=(4,5);print @a,scalar @{$n};'],
 ['array-arrow','my $n="a";$n->[2]=7;print $a[2],scalar @a;'],
 ['hash-symbol','our %h=(a=>1);my $n="h";print $n->{a};$n->{b}=2;print $h{b};'],
 ['hash-vivify','my $n="h";%{$n}=(a=>3);print $h{a},scalar keys %{$n};'],
 ['missing-read','my $n="missing";print defined(${$n})?1:0;print scalar @{$n},scalar keys %{$n};'],
 ['symbol-name-expression','my $a="he";${$a."llo"}=12;print $hello;'],
];
cases.push(
 ['code-symbol','sub f{return $_[0]+1}my $n="f";print $n->(4);'],
 ['code-reference','sub f{return 8}my $n="f";my $r=\\&{$n};print $r->(),ref($r);'],
 ['code-package','package A;sub f{return 8}my $n="f";print $n->();package B;print "A::f"->();'],
 ['amp-explicit','sub f{print scalar @_,join(":",@_)}&f(2,3);&f();'],
 ['amp-implicit','sub g{$_[0]=7;push @_,8;print join(":",@_)}sub f{&g;print scalar @_}my $a=2;f($a);print $a;'],
 ['amp-code-reference','sub g{print join(":",@_)}sub f{my $r=\\&g;&$r;&$r(4)}f(1,2);'],
 ['amp-hasargs','sub g{my @c=caller(0);print $c[4]}sub f{&g;&g();g()}f(1);'],
 ['amp-prototype','sub f(){42}print &f(3),&f;'],
 ['amp-bitwise','sub f{3}print 7&3,":",&f&1,":",1&&2;'],
);
cases.push(
 ['goto-arguments','sub g{$_[0]=9;return join(":",@_)}sub f{push @_,3;goto &g}my $a=1;print f($a,2),":",$a;'],
 ['goto-local','our $x=1;sub g{print $x,join(":",@_)}sub f{local $x=4;$_[0]=7;goto &g}my $n=2;f($n);'],
 ['goto-caller','sub g{my @c=caller(0);print $c[0],":",$c[1],":",$c[2],":",$c[3],":",$c[4];print defined(caller(1))?1:0}sub f{goto &g}f();'],
 ['goto-context','sub g{return wantarray?(2,3):defined(wantarray)?7:print "V"}sub f{goto &g}my @a=f();print @a,scalar f();f();'],
 ['goto-expression','sub g{return $_[0]+1}sub which{return \\&g}sub f{goto &{which()}}print f(4);'],
 ['goto-do','sub g{return $_[0]+1}sub f{do {goto &g}}print f(4);'],
 ['goto-loop','sub g{print $_[0];return 8}sub f{for(1..3){goto &g}}print f(4);'],
 ['goto-local-args','sub g{print join(":",@_)}sub f{local @_=(7,8);goto &g}f(1,2);'],
 ['goto-amp-hasargs','sub g{my @c=caller(0);print $c[4]?1:0}sub f{goto &g}sub h{&f;&f()}h();'],
 ['goto-recursion','sub f{if($_[0]){$_[0]--;goto &f}return 9}my $n=20;print f($n),":",$n;'],
);

cases.push(
 ['glob-display','our $x=4;my $g=*x;print $g,":",ref(\\*x);'],
 ['glob-code-slot','sub f{3}my $r=*f{CODE};print $r->(),ref($r);'],
 ['glob-scalar-slot','our $x=4;my $r=*x{SCALAR};$$r=8;print $x,ref($r);'],
 ['glob-array-slot','our @x=(1,2);my $r=*x{ARRAY};push @$r,3;print @x,ref($r);'],
 ['glob-hash-slot','our %x=(a=>1);my $r=*x{HASH};$r->{b}=2;print $x{b},ref($r);'],
 ['glob-missing-slot','print defined(*x{CODE})?1:0,defined(*x{ARRAY})?1:0,ref(*x{SCALAR});'],
 ['glob-self','my $r=*x{GLOB};print ref($r),*{$r};'],
 ['glob-alias','our $x=4;*y=*x;$y=8;print $x,$y;@x=(2,3);print @y;'],
 ['glob-scalar-alias','my $x=4;*y=\\$x;$y=8;print $x,$y;'],
 ['glob-array-alias','my @x=(2,3);*y=\\@x;push @y,4;print @x;'],
 ['glob-code-alias','sub f{3}*g=\\&f;my $old=\\&g;*g=sub{4};print g(),$old->();'],
 ['glob-ref-alias','our $x=3;*y=\\*x;$y=4;print $x,ref(\\*y);'],
 ['glob-dynamic','our $x=3;my $n="x";my $r=*$n{SCALAR};$$r=4;print $x;'],
 ['glob-multiply','sub f{3}my $n=4;print 2*$n,":",2*f(),":",ref(*f{CODE});'],
);

cases.push(
 ['glob-name','print *x{NAME},":",*x{PACKAGE};package A;print *y{NAME},":",*y{PACKAGE};'],
 ['glob-name-alias','*A::x=*B::y;print *A::x,":",*A::x{NAME},":",*A::x{PACKAGE};'],
 ['glob-slot-expression','our $x=4;my $s="SCALAR";my $r=*x{$s};print $$r,defined(*x{"no"})?1:0;'],
 ['glob-hash-alias','my %x=(a=>3);*y=\\%x;$y{a}=4;print $x{a};'],
);

cases.push(
 ['glob-local','our $x=3;our @x=(4,5);{local *x;$x=8;@x=(9);print $x,@x}print $x,@x;'],
 ['glob-local-alias','our $x=3;our $z=9;*y=*x;{local *y=*z;$y=8;print $x,$y,$z}print $x,$y,$z;'],
 ['glob-local-code','sub f{3}{local *f=sub{4};print f()}print f();'],
 ['glob-local-exception','our $x=3;eval{local *x;$x=4;die "x"};print $x;'],
 ['glob-local-tail','our $x=3;sub g{print $x}sub f{local *x;$x=4;goto &g}f();'],
);

cases.push(
 ['stash-code','package P;sub f{7}package main;print exists($P::{f})?1:0;my $r=*{$P::{f}}{CODE};print $r->();'],
 ['stash-root','package P;sub f{7}package main;print exists($::{"P::"})?1:0;my $p=*{$::{"P::"}}{HASH};print exists($p->{f})?1:0;'],
 ['stash-scalar','$P::x=4;my $r=*{$P::{x}}{SCALAR};$$r=5;print $P::x;'],
 ['stash-missing','print exists($::{"Absent::"})?1:0;print exists($::{"Absent::"})?1:0;'],
 ['stash-nested','package A::B;sub f{7}package main;print exists($A::{"B::"})?1:0;my $r=*{$A::B::{f}}{CODE};print $r->();'],
);

cases.push(
// 2026-10-16: Adapted Carp::_fetch_sub for stash lookup tests; Larry Wall and Andrew Main (Zefram), Perl terms.
// https://github.com/Perl/perl5/blob/v5.44.0/dist/Carp/lib/Carp.pm#L28-L39
 ['stash-fetch-sub',`sub fetch_sub { my($pack,$sub)=@_; $pack.='::';return unless exists($::{$pack}); for($::{$pack}){return unless ref \\$_ eq 'GLOB' && *$_{HASH} && exists $$_{$sub};for($$_{$sub}){return ref \\$_ eq 'GLOB' ? *$_{CODE} : undef}} } package P;sub f{7}package main;my $r=fetch_sub('P','f');print $r->();print defined(fetch_sub('P','absent'))?1:0;print defined(fetch_sub('Absent','f'))?1:0;print exists($P::{absent})?1:0;print exists($::{'Absent::'})?1:0;`],
 ['glob-deref','our $x=3;my $g=*x;print $$g;$$g=4;print $x;our @x=(5,6);print @$g;'],
);

cases.push(
 ['glob-warning','sub f(){1}*f=sub{2};print f(),(\\&f)->();'],
 ['glob-warning-equal','sub f(){1}*f=sub(){1};print f(),(\\&f)->();'],
 ['glob-warning-new','sub f(){1}*f=sub(){2};print f(),(\\&f)->();'],
 ['glob-warning-proto','sub f{1}*f=sub(){2};print f();'],
 ['glob-warning-package','package P;sub f(){1}*f=sub{2};print f(),(\\&f)->();'],
 ['glob-warning-hook','sub f(){1}$SIG{__WARN__}=sub{print "W:",$_[0]};*f=sub{2};print f(),(\\&f)->();'],
 ['glob-warning-hook-die','sub f(){1}$SIG{__WARN__}=sub{die "hook"};eval{*f=sub{2}};my $r=\\&f;print $r->();'],
);

cases.push(
 ['glob-warning-alias','sub f(){1}*g=*f;*g=sub{2};my $r=\\&f;print $r->();'],
 ['glob-warning-hook-dies','sub f(){1}$SIG{__WARN__}=sub{die "hook\n"};eval{*f=sub{2}};print $@;'],
 ['glob-warning-nested-hook','sub f(){1}sub g(){2}$SIG{__WARN__}=sub{print "W:",$_[0];*g=sub{3};};*f=sub{4};'],
 ['glob-warning-local','sub f(){1}{local *f=sub{2};my $r=\\&f;print $r->()}'],
);

cases.push(
 ['stub-static','my $r=\\&f;print ref($r),defined(&f)?1:0;*f=sub{7};print $r->(),defined(&f)?1:0;'],
 ['stub-dynamic','my $n="f";my $r=\\&{$n};print ref($r);*f=sub{7};print $r->();'],
 ['stub-begin','BEGIN{$r=\\&f}sub f{7}print $r->();'],
 ['stub-later-replace','my $r=\\&f;my $new=sub{7};*f=$new;my $old=\\&f;*f=sub{8};print $r->(),$old->(),f(),$new->();'],
 ['stub-defined','print defined(&missing)?1:0;sub f{undef}print defined(&f)?1:0,defined(&f())?1:0;'],
);

cases.push(
 ['stash-compiled-name','print exists($::{x})?1:0;our $x;print ref(*x{SCALAR});print exists($::{a})?1:0;our @a;print ref(*a{ARRAY});'],
 ['stash-dead-code','print exists($P::{x})?1:0;if(0){$P::x=4}print defined(*P::x{SCALAR})?1:0;'],
 ['stash-keys','package P;our $x;our @a;sub f{7}package main;print join(":",sort keys %P::);'],
);

cases.push(
 ['goto-outside','sub f{}goto &f;'],
 ['goto-eval','sub f{}eval{goto &f};print $@;'],
 ['goto-eval-sub','sub f{}sub g{eval{goto &f};print $@}g();'],
);

cases.push(
 ['shared-local-scalar','our $a=1;*b=*a;my $r=\\$a;{local $a=2;print $a,$b,$$r}print $a,$b;'],
 ['shared-slot-replace','our @a=(1);*b=*a;my @c=(2,3);*a=\\@c;print @b;push @b,4;print @c;'],
 ['amp-expression-side-effect','sub f{print join(":",@_)}sub name{print "N";return "f"}sub g{&{name()}}g(2,3);'],
 ['stub-repeat','my $r=\\&f;*f=sub{7};print $r->();*f=sub{8};print $r->();'],
 ['glob-slot-page','my $x=7;my $s="a" x 4094 . "SCALAR";my $r=*x{substr($s,4094)};print ref($r);'],
);

cases.push(
 ['local-symbol-scalar','our $x=3;my $n="x";{local $$n=7;print $x}print $x;'],
 ['local-symbol-array','our @a=(2,3);my $n="a";{local @{$n}=(4,5);print @a}print @a;'],
 ['local-symbol-hash','our %h=(x=>2);my $n="h";{local %{$n}=(x=>4);print $h{x}}print $h{x};'],
 ['local-hard-reference','my $r=\\$x;eval{local $$r=3};print $@;'],
 ['local-root','local $x=2;print $x;'],
 ['glob-empty','*{""}=sub{7};my $r=*{""}{CODE};print $r->();'],
 ['caller-anon-package','package A;sub f{my $s=sub{print scalar caller;};$s->();}package B;A->f();'],
 ['runtime-stash-name','*{"main::A::f"}=sub{print ref($_[0]);};my $o=bless {},"A";$o->f();'],
);

cases.push(
 ['main-stash','our $x=7;print exists $::{"main::"}?1:0;print *main::{NAME},":",*main::{PACKAGE};my $h=*{$::{"main::"}}{HASH};print ${$h->{x}};'],
 ['main-stash-local','our $x=7;{local *main::;our $y=8;print $y}print $x;'],
 ['local-symbol-return','our $x=3;sub f{my $n="x";local $$n=8;return $x}print f(),$x;'],
);

cases.push(
 ['glob-direct-call','sub f{7}my $g=*f;print $g->();my $r=\\*f;eval{print $r->()};print $@;'],
 ['initial-error-slot','print defined($@)?1:0,":",length $@;$@=undef;print defined($@)?1:0;'],
);

cases.push(
 ['undefined-stub','my $r=\\&missing;eval{$r->()};print $@;'],
 ['undefined-symbol','my $n="missing";eval{$n->()};print $@;'],
 ['undefined-qualified','my $n="P::missing";eval{$n->()};print $@;'],
 ['undefined-goto','sub f{goto &missing}eval{f()};print $@;'],
 ['undefined-static','eval{Missing::f()};print $@;'],
);

cases.push(
 ['glob-amp-call','sub f{7}my $g=*f;print &$g;my $u=*later;my $r=\\&{$u};*later=sub{8};print $r->();'],
);
