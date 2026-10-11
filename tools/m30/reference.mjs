import fs from 'node:fs';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
export const perl=path.resolve('build/m0/reference/perl-5.44.0/perl');
export const env=Object.fromEntries(Object.entries(process.env).filter(([k])=>!k.startsWith('PERL')));
const show='my @c=caller(0);print scalar(@c),":";my $i=0;while($i<11){print defined($c[$i])?$c[$i]:"U","|";$i++}print "\\n";';
export const cases=[
 ['public-example',fs.readFileSync('examples/m30/diagnostics.pl','utf8')],
 ['caller-phase-depth','sub f{my @a=caller(1);my @b=caller(2);print $a[3],":",$b[3],"|"}BEGIN{f()}UNITCHECK{f()}CHECK{f()}INIT{f()}END{f()}'],
 ['caller-import-depth','use A;',{'lib/A.pm':'package A;sub import{my @a=caller(1);my @b=caller(2);print $a[3],":",$b[3]}1;'}],
 ['caller-nested-use','use A;',{'lib/A.pm':'package A;use B;1;','lib/B.pm':'package B;sub import{my $n=0;while($n<6){my @c=caller($n);print defined($c[3])?$c[3]:"U","|";$n++}}1;'}],
 ['hook-require-uncaught','$SIG{__DIE__}=sub{print "D:",$_[0]};require A;',{'lib/A.pm':'die "bad\\n";'}],
 ['hook-require-local','$SIG{__DIE__}=sub{print "A:",$_[0]};eval{require A};print "E:",$@;',{'lib/A.pm':'local $SIG{__DIE__}=sub{print "B:",$_[0]};die "bad\\n";'}],
 ['hook-import-local','BEGIN{$SIG{__DIE__}=sub{print "A:",$_[0]}}use A;',{'lib/A.pm':'package A;sub import{local $SIG{__DIE__}=sub{print "B:",$_[0]};die "bad\\n"}1;'}],
 ['hook-require-hook-die','$SIG{__DIE__}=sub{die "changed\\n"};eval{require A};print $@;',{'lib/A.pm':'die "bad\\n";'}],
 ['hook-nested-require','$SIG{__DIE__}=sub{print "D:",$_[0]};eval{require A};print "E:",$@;',{'lib/A.pm':'require B;1;','lib/B.pm':'die "bad\\n";'}],
 ['hook-propagate-keeps-error','package E;sub PROPAGATE{eval{die "inner\\n"};return "done\\n"}package main;eval{$@=bless {},"E";die};print $@;'],
 ['caller-import','use A;',{'lib/A.pm':'package A;sub import{'+show+'}1;'}],
 ['caller-use-depth','use A;',{'lib/A.pm':'package A;my @c=caller(1);print defined($c[3])?$c[3]:"U";1;'}],
 ['caller-BEGIN','BEGIN{'+show+'}'],
 ['caller-END','END{'+show+'}'],
 ['caller-hints','sub g{my @c=caller(0);print $c[8],":"}sub f{g();my $x;g();{g();local $y;g()}g()}f();'],
 ['caller-hook','$SIG{__WARN__}=sub{'+show+'};warn "x\\n";'],
 ['hook-import-failure','BEGIN{$SIG{__DIE__}=sub{print "D:",$_[0]}}use A;',{'lib/A.pm':'package A;sub import{die "bad\\n"}1;'}],
 ['hook-require-failure','$SIG{__DIE__}=sub{print "D:",$_[0]};eval{require A};print "E:",$@;',{'lib/A.pm':'die "bad\\n";'}],
 ['local-nested','my %h=(a=>1);{local $h{a}=2;{local $h{a}=3;print $h{a}}print $h{a}}print $h{a};'],
 ['local-replace','my %h=(a=>1);{local $h{a}=2;%h=(b=>3)}print $h{a},$h{b};'],
 ['propagate-sees-error','package E;sub PROPAGATE{print ref($@),":";return "x"}package main;eval{$@=bless {},"E";die};print $@;'],
 ['propagate-no-method','package E;package main;eval{$@=bless {},"E";die};print ref($@);'],
 ['propagate','package E;sub PROPAGATE{print ref($_[0]),":",$_[1],":",$_[2],"|";return "new\\n"}package main;eval{$@=bless {},"E";die};print $@;'],
 ['propagate-undef','package E;sub PROPAGATE{return undef}package main;eval{$@=bless {},"E";die};print $@;'],
 ['propagate-ref','package E;sub PROPAGATE{return []}package main;eval{$@=bless {},"E";die};print ref($@);'],
 ['propagate-failure','package E;sub PROPAGATE{die "bad\\n"}package main;eval{$@=bless {},"E";die};print $@;'],
 ['propagate-hook','package E;sub PROPAGATE{return "new\\n"}package main;$SIG{__DIE__}=sub{print "D:",$_[0]};eval{$@=bless {},"E";die};print "E:",$@;'],
 ['die-uncaught-hook','$SIG{__DIE__}=sub{print "D:",$_[0]};die "x\\n";'],
 ['hook-location','$SIG{__WARN__}=sub{print $_[0]};\nwarn "hello";'],
 ['die-to-warn','$SIG{__DIE__}=sub{warn "inner\\n"};$SIG{__WARN__}=sub{print "W:",$_[0]};eval{die "outer\\n"};print $@;'],
 ['warn-to-die','$SIG{__WARN__}=sub{die "inner\\n"};$SIG{__DIE__}=sub{print "D:",$_[0]};eval{warn "outer\\n"};print $@;'],
 ['hook-named','sub h{print "H:",$_[0]}$SIG{__WARN__}="main::h";warn "x\\n";'],
 ['hook-undef','{local $SIG{__WARN__};warn "x\\n";}warn "y\\n";'],
 ['hook-runtime-error','$SIG{__DIE__}=sub{print "D:",$_[0]};eval{my $n=1/0};print "E:",$@;'],
 ['hook-caught-return','$SIG{__DIE__}=sub{eval{die "inner\\n"};print "H:",$@};eval{die "outer\\n"};print "E:",$@;'],
 ['hook-reference','$SIG{__DIE__}=sub{print ref($_[0])};eval{die []};print ref($@);'],
 ['hook-restores-guard','$SIG{__DIE__}=sub{die "inner\\n"};eval{die "outer\\n"};$SIG{__DIE__}=sub{print "D"};eval{die "next\\n"};print $@;'],
 ['warn-hook','$SIG{__WARN__}=sub{print "W:",$_[0]};warn "hello\\n";print "R";'],
 ['die-hook','$SIG{__DIE__}=sub{print "D:",$_[0]};eval{die "hello\\n"};print "E:",$@;'],
 ['warn-local','$SIG{__WARN__}=sub{print "A"};{local $SIG{__WARN__}=sub{print "B"};warn "x\\n";}warn "y\\n";'],
 ['warn-nested','$SIG{__WARN__}=sub{print "W";warn "inner\\n"};warn "outer\\n";'],
 ['die-nested','$SIG{__DIE__}=sub{print "D";die "inner\\n"};eval{die "outer\\n"};print $@;'],
 ['warn-die','$SIG{__WARN__}=sub{die "inner\\n"};eval{warn "outer\\n"};print $@;'],
 ['hook-readonly','$SIG{__WARN__}=sub{$_[0]="changed"};eval{warn "x\\n"};print $@;'],
 ['local-element','my %h=(a=>1);{local $h{a}=2;print $h{a}}print $h{a};{local $h{b}=3;print $h{b}}print exists($h{b})?"bad":"X";'],
 ['local-undef','my %h=(a=>undef);{local $h{a}=2}print exists($h{a})?"E":"bad";print defined($h{a})?"bad":"U";'],
 ['local-exception','my %h=(a=>1);eval{local $h{a}=2;die "x\\n"};print $h{a};'],
 ['local-arg-alias','my %h=(a=>1);sub f{local $h{a}=2;$_[0]=3;print $h{a}}f($h{a});print $h{a};'],
 ['caller-anonymous-package','package A;my $f=sub{'+show+'};$f->();'],
 ['source-position','print __FILE__,":",__LINE__,"\\n";\nprint __LINE__,"\\n";'],
 ['source-trivia','print __LINE__\n,":",__FILE__\n,"\\n";'],
 ['source-module','require A;print __FILE__,":",__LINE__; ',{'lib/A.pm':'print __FILE__,":",__LINE__,"|";1;'}],
 ['caller-void','sub f{'+show+'}f();'],
 ['caller-scalar','sub f{'+show+'}my $x=f();'],
 ['caller-list','sub f{'+show+'}my @x=f();'],
 ['caller-anonymous','my $f=sub{'+show+'};$f->();'],
 ['caller-eval','eval{'+show+'};'],
 ['caller-require','require A;',{'lib/A.pm':show+'1;'}],
 ['caller-depth','package P;sub f{my @c=caller(1);print join(":",$c[0],$c[1],$c[2],$c[3]);}package Q;sub g{P::f()}package R;Q::g();'],
 ['caller-outside','my @a=caller(0);print scalar(@a),":",defined(caller(0))?"bad":"U";'],
 ['caller-negative','sub f{my @a=caller(-1);print scalar(@a),":",defined(caller(-1))?"bad":"U";}f();'],
];
export function reference(name,code,modules={}){
 const cwd=path.resolve('build/m30/reference',name);fs.mkdirSync(cwd,{recursive:true});fs.writeFileSync(path.join(cwd,'case.pl'),code);
 for(const [name,code] of Object.entries(modules)){const file=path.join(cwd,name);fs.mkdirSync(path.dirname(file),{recursive:true});fs.writeFileSync(file,code);}
 const r=spawnSync(perl,['-Ilib','case.pl'],{cwd,env,encoding:'utf8',timeout:5000});if(r.error)throw r.error;
 return {status:r.status,stdout:r.stdout,stderr:r.stderr};
}
if(process.argv[1]===new URL(import.meta.url).pathname){const records=cases.map(([name,code,modules])=>({name,code,modules,result:reference(name,code,modules)}));fs.writeFileSync('build/m30/reference.json',JSON.stringify(records,null,2)+'\n');for(const row of records)console.log(row.name,JSON.stringify(row.result));}
