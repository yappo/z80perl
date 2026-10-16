import fs from 'node:fs';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
export function reference(name,code){
 const cwd=path.resolve('build/m34/reference',name);fs.mkdirSync(cwd,{recursive:true});fs.writeFileSync(path.join(cwd,'case.pl'),code);
 const env=Object.fromEntries(Object.entries(process.env).filter(([k])=>!k.startsWith('PERL')));
 const r=spawnSync(path.resolve('build/m0/reference/perl-5.44.0/perl'),['case.pl'],{cwd,env,timeout:5000});if(r.error)throw r.error;return {status:r.status,stdout:r.stdout.toString(),stderr:r.stderr.toString(),stdoutBytes:[...r.stdout]};
}
export const cases=[
 ['parent','package A;sub f{print $_[0],":",$_[1]}package B;our @ISA=("A");package main;B->f(3);'],
 ['diamond','package A;sub f{1}package B;our @ISA=("A");package C;our @ISA=("A");sub f{2}package D;our @ISA=("B","C");package main;print D->f();'],
 ['replace-parents','package A;sub f{1}package B;sub f{2}package C;our @ISA=("A");package main;print C->f();@C::ISA=("B");print C->f();'],
 ['super','package A;sub f{1}package B;our @ISA=("A");sub f{my $s=shift;return 2+$s->SUPER::f()}package C;our @ISA=("B");package main;print C->f();'],
 ['qualified','package A;sub f{1}package B;our @ISA=("A");package C;sub f{2}package main;print C->B::f();'],
 ['code-method','my $c=sub{print $_[0],":",$_[1]};"ABC"->$c(3);'],
 ['isa','package A;package B;our @ISA=("A");package main;print B->isa("A")?1:0,B->isa("B")?1:0,B->isa("UNIVERSAL")?1:0,B->isa("C")?1:0;'],
 ['can','package A;sub f{7}package B;our @ISA=("A");package main;my $c=B->can("f");print ref($c),$c->(),defined(B->can("x"))?1:0;'],
 ['native-ref','my $c=UNIVERSAL->can("isa");print ref($c),$c->("UNIVERSAL","UNIVERSAL");'],
 ['direct-isa','print UNIVERSAL::isa([],"ARRAY"),UNIVERSAL::isa({},"HASH"),UNIVERSAL::isa(undef,"A")//"U";'],
];
cases.push(
 ['cycle','package A;our @ISA=("B");sub f{1}package B;eval{@ISA=("A")};print $@;package main;print A->f();'],
 ['version','package A;our $VERSION=3;package main;print A->VERSION, A->VERSION(2);'],
 ['version-string','package A;our $VERSION="003";package main;print A->VERSION("2");'],
 ['version-low','package A;our $VERSION=3;package main;eval{A->VERSION(4)};print $@;'],
 ['version-absent','eval{Absent->VERSION(2)};print $@;print defined(Absent->VERSION)?1:0;'],
 ['code-unblessed','my $c=sub{print ref($_[0]),$_[1]};my $a=[];$a->$c(3);'],
 ['local-isa','package A;sub f{1}package B;sub f{2}package C;our @ISA=("A");package main;print C->f();{local @C::ISA=("B");print C->f()}print C->f();'],
 ['parent-element','package A;sub f{1}package B;sub f{2}package C;our @ISA=("A");package main;my $r=\\$C::ISA[0];print C->f();$$r="B";print C->f();'],
 ['glob-isa','package A;sub f{1}package B;sub f{2}package C;package main;my @p=("A");*C::ISA=\\@p;print C->f();$p[0]="B";print C->f();'],
);
cases.push(
 ['native-void','UNIVERSAL::isa("A","A");UNIVERSAL->can("isa");print 7;'],
 ['native-goto','sub f{goto &UNIVERSAL::isa}print f("A","UNIVERSAL");'],
 ['native-amp','sub f{&UNIVERSAL::isa}print f("A","UNIVERSAL");'],
 ['native-defined','print defined(&UNIVERSAL::isa)?1:0;my $r=\\&UNIVERSAL::can;print ref($r);'],
 ['version-undefined','package A;sub x{}package main;eval{A->VERSION(1)};print $@;'],
 ['version-format','package B;our $VERSION="003";package main;eval{B->VERSION("004")};print $@;'],
 ['missing-class-isa','print NoSuch->isa("NoSuch")?1:0,NoSuch->isa("UNIVERSAL")?1:0;'],
 ['super-variable','package A;sub f{3}package B;our @ISA=("A");sub f{my $s=shift;my $m="SUPER::f";return $s->$m()+1}package C;our @ISA=("B");package main;print C->f();'],
 ['qualified-super','package A;sub f{3}package B;our @ISA=("A");sub f{4}package C;package main;print C->B::SUPER::f();'],
 ['parent-code-replace','package A;sub f{3}package B;our @ISA=("A");package main;my $r=B->can("f");*A::f=sub{4};print B->f(),$r->();'],
 ['universal-override','package A;sub can{7}sub isa{8}sub VERSION{9}package main;print A->can("f"),A->isa("Z"),A->VERSION;'],
 ['blessed-isa','package A;package B;our @ISA=("A");package main;my $r=bless {},"B";print $r->isa("A"),$r->isa("HASH"),$r->isa("ARRAY")?1:0;'],
 ['method-context','package A;sub f{return wantarray?(2,3):defined(wantarray)?4:print "V"}package B;our @ISA=("A");package main;print B->f();print scalar B->f();B->f();'],
);
cases.push(
 ['isa-append','package A;sub f{1}package B;sub g{2}package C;our @ISA=("A");package main;push @C::ISA,"B";print C->f(),C->g();pop @C::ISA;print C->can("g")?1:0;'],
 ['isa-shift','package A;sub f{1}package B;sub f{2}package C;our @ISA=("A","B");package main;shift @C::ISA;print C->f();shift @C::ISA;print C->can("f")?1:0;'],
 ['isa-alias','package A;sub f{1}package B;sub f{2}package C;our @ISA=("A");package D;package main;*D::ISA=*C::ISA;print D->f();@C::ISA=("B");print D->f();'],
 ['isa-native-local','{local *UNIVERSAL::isa=sub{9};print "A"->isa("B")}print "A"->isa("UNIVERSAL");'],
 ['native-goto-do','sub f{do{goto &UNIVERSAL::isa}}print f("A","UNIVERSAL");'],
 ['native-goto-local','package A;our @ISA=("B");package B;sub f{}package main;sub f{local @A::ISA=();goto &UNIVERSAL::isa}print f("A","B");'],
 ['can-noncreating','print exists($::{"NoSuch::"})?1:0;my $r="NoSuch"->can("no");print exists($::{"NoSuch::"})?1:0,defined($r)?1:0;'],
 ['isa-main','print "main"->isa("main"),"UNIVERSAL"->isa("UNIVERSAL");'],
 ['isa-absent-parent','package A;our @ISA=("NotDefined");package main;print A->isa("NotDefined");'],
 ['can-qualified','package A;sub f{7}package B;our @ISA=("A");package C;package main;my $c=C->can("B::f");print $c->();'],
 ['isa-inheritance-universal','package Root;sub f{7}package UNIVERSAL;our @ISA=("Root");package A;package main;print A->f();'],
 ['cycle-self','package A;eval{@ISA=("A")};print $@;'],
 ['cycle-three','package A;our @ISA=("B");package B;our @ISA=("C");package C;eval{@ISA=("A")};print $@;'],
 ['cycle-unrelated-glob','package A;eval{@ISA=("A")};package main;*foo=sub{7};print foo();'],
 ['cycle-detached','package A;our @ISA=("B");my $old=\\@ISA;{local @ISA;package C;eval{@ISA=("C")};package A;push @$old,"Z";print "ok";}'],
);
cases.push(
 ['isa-normalized','package A;sub f{}package main;my $a=bless {},"main::A";print A->isa("main::A"),$a->isa("A"),$a->isa("main::A");'],
 ['isa-universal-parent','package Root;package UNIVERSAL;our @ISA=("Root");package A;package main;print A->isa("Root");'],
);

cases.push(
 ['isa-empty-package','package A;package B {}package main;print A->isa("A"),B->isa("B"),exists($::{"A::"})?1:0;'],
 ['cycle-unrelated-isa','package A;eval{@ISA=("A")};package B;our @ISA=("C");package main;print "ok";'],
);

cases.push(
 ['native-usage','eval{UNIVERSAL::isa()};print $@;eval{UNIVERSAL::can(1)};print $@;eval{UNIVERSAL::VERSION()};print $@;'],
 ['version-extra','package A;our $VERSION=3;package main;print A->VERSION(2,99);'],
);

cases.push(
 ['isa-type-spelling','print UNIVERSAL::isa([],"main::ARRAY")?1:0,UNIVERSAL::isa([],"ARRAY")?1:0;'],
 ['isa-number','print defined(UNIVERSAL::isa(0,"UNIVERSAL"))?1:0,defined(UNIVERSAL::isa(1,"UNIVERSAL"))?1:0;print ref(UNIVERSAL::can(1,"isa"));'],
);
