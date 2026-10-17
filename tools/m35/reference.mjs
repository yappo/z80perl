import fs from 'node:fs';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
export function reference(name,code){
 const cwd=path.resolve('build/m35/reference',name);fs.mkdirSync(cwd,{recursive:true});fs.writeFileSync(path.join(cwd,'case.pl'),code);
 const env=Object.fromEntries(Object.entries(process.env).filter(([k])=>!k.startsWith('PERL')));
 const r=spawnSync(path.resolve('build/m0/reference/perl-5.44.0/perl'),['case.pl'],{cwd,env,timeout:5000});if(r.error)throw r.error;return {status:r.status,stdout:r.stdout.toString(),stderr:r.stderr.toString()};
}
export const cases=[
 ['function','sub AUTOLOAD{print $AUTOLOAD,":",$_[0];return 7}print missing(3);'],
 ['package-function','package A;sub AUTOLOAD{print $AUTOLOAD,":",$_[0];8}package main;print A::missing(3);'],
 ['method','package A;sub AUTOLOAD{print $AUTOLOAD,":",$_[0],":",$_[1];9}package main;print A->missing(3);'],
 ['inherited-method','package A;sub AUTOLOAD{print $AUTOLOAD,":",$_[0];7}package B;our @ISA=("A");package main;print B->missing();'],
 ['inherited-function','package A;sub AUTOLOAD{7}package B;our @ISA=("A");package main;eval{B::missing()};print $@;'],
 ['autoload-itself','eval{Absent->AUTOLOAD()};print $@;'],
 ['can','package A;sub AUTOLOAD{die "bad"}package main;print defined(A->can("missing"))?1:0;'],
 ['code-stub','sub AUTOLOAD{print $AUTOLOAD;$_[0]}my $r=\\&missing;print $r->(7);'],
 ['symbolic','package A;sub AUTOLOAD{print $AUTOLOAD;$_[0]}package main;my $n="A::missing";print &$n(7);'],
 ['alias','package A;sub handler{print $AUTOLOAD;7}package B;*AUTOLOAD=\\&A::handler;package main;print B->missing();'],
 ['nested','sub AUTOLOAD{my $n=$AUTOLOAD;if($_[0]){nested(0)}print $n,":",$AUTOLOAD,";"}outer(1);print $AUTOLOAD;'],
 ['super','package A;sub AUTOLOAD{print $AUTOLOAD;7}package B;our @ISA=("A");sub f{shift->SUPER::missing()}package main;print B->f();'],
 ['explicit-method','package A;sub AUTOLOAD{print $AUTOLOAD;7}package B;package main;print B->A::missing();'],
 ['tail','sub real{print $_[0];return 8}sub AUTOLOAD{goto &real}print missing(7);'],
];

cases.push(
 ['does-override','package A;sub isa{print wantarray?"L":"S";return "yes"}package main;print A->DOES("R");'],
 ['does-self','package A;sub isa{die "bad"}package main;print A->DOES("A");'],
 ['does-default','package A;package B;our @ISA=("A");package main;print B->DOES("A")?1:0,B->DOES("Z")?1:0;'],
 ['does-nested','package A;sub isa{print B->DOES("R");return 9}package B;sub isa{0}package main;print A->DOES("R");'],
 ['does-context','package A;sub isa{print wantarray?"L":"S";return 8}package main;A->DOES("R");my @a=A->DOES("R");print scalar @a,":",$a[0];'],
 ['does-exception','package A;sub isa{die "oops\n"}package main;eval{A->DOES("R")};print $@;print 7;'],
 ['does-goto','package A;sub isa{goto &f}sub f{9}package main;print A->DOES("R");'],
 ['does-goto-native','package A;sub isa{goto &UNIVERSAL::isa}package main;print A->DOES("UNIVERSAL");'],
 ['does-tail','sub f{goto &UNIVERSAL::DOES}print f("A","UNIVERSAL");'],
 ['does-empty','print UNIVERSAL::DOES(undef,"A")?1:0,UNIVERSAL::DOES(3,"3")?1:0,UNIVERSAL::DOES("","")?1:0;'],
 ['does-usage','eval{UNIVERSAL::DOES()};print $@;'],
);

cases.push(
 ['does-unblessed','eval{UNIVERSAL::DOES([],"ARRAY")};print $@;'],
 ['missing-existing','package A;package main;eval{A->missing()};print $@;'],
 ['missing-undef','my $x;eval{$x->missing()};print $@;'],
 ['missing-unblessed','my $x=[];eval{$x->missing()};print $@;'],
 ['missing-empty','my $x="";eval{$x->missing()};print $@;'],
 ['missing-super','package A;sub f{shift->SUPER::missing()}package main;eval{A->f()};print $@;'],
 ['autoload-local','sub AUTOLOAD{print $AUTOLOAD} {local $AUTOLOAD="old";missing();print $AUTOLOAD}print defined($AUTOLOAD)?$AUTOLOAD:"U";'],
 ['autoload-replace','sub AUTOLOAD{print 1;*AUTOLOAD=sub{print 2}}missing();missing();'],
 ['autoload-list','sub AUTOLOAD{return wantarray?(2,3):defined(wantarray)?4:print "V"}print missing();print scalar missing();missing();'],
 ['autoload-stub-method','package A;sub AUTOLOAD{print $AUTOLOAD;7}package main;my $r=\\&A::missing;print A->missing();'],
);
