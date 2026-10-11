import fs from 'node:fs';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
export const perl=path.resolve('build/m0/reference/perl-5.44.0/perl');
export const env=Object.fromEntries(Object.entries(process.env).filter(([k])=>!k.startsWith('PERL')));
export const cases=[
 ['anonymous-parent','my $f=sub{my $x;BEGIN{$x=7}print defined($x)?$x:"undef";END{print defined($x)?$x:"undef"}};$f->();$f->();'],
 ['sub-two-begin','sub f{my $x;BEGIN{$x=7}BEGIN{$x++}print defined($x)?$x:"undef"}f();f();'],
 ['captured-parent','my $x;BEGIN{$x=3}sub f{print $x}f();'],
 ['end-escape','my $f;BEGIN{my $x=3;$f=sub{++$x}}END{print $f->()}print $f->();'],
 ['begin-nested-local','BEGIN{local $g=2;print $g}print defined($g)?$g:"undef";'],
 ['caught-inner-eval','BEGIN{eval{die "bad\\n"};print $@}print "R";'],
 ['failed-module-queue','eval{require A};print "X";',{'lib/A.pm':'UNITCHECK{print "bad"}UNITCHECK{die "bad\\n"}END{print "E"}1;'}],
 ['initial-failed-module','UNITCHECK{print "U"}CHECK{print "C"}END{print "E"}use A;',{'lib/A.pm':'UNITCHECK{print "bad"}BEGIN{die "bad\\n"}1;'}],
 ['syntax-tail','UNITCHECK{print "U"}CHECK{print "C"}END{print "E"}my ;'],
 ['init-load','INIT{require A;print "I"}print "R";',{'lib/A.pm':'CHECK{print "bad"}INIT{print "bad"}UNITCHECK{print "U"}END{print "E"}1;'}],
 ['check-load','CHECK{require A;print "C"}print "R";',{'lib/A.pm':'CHECK{print "c"}INIT{print "bad"}UNITCHECK{print "U"}END{print "E"}1;'}],
 ['no-caught','eval{require B};print $@;',{'lib/B.pm':'no A;1;','lib/A.pm':'package A;sub unimport{die "bad\\n"}1;'}],
 ['order','END{print "E1"}INIT{print "I1"}CHECK{print "C1"}UNITCHECK{print "U1"}BEGIN{print "B1"}END{print "E2"}INIT{print "I2"}CHECK{print "C2"}UNITCHECK{print "U2"}BEGIN{print "B2"}print "R";'],
 ['nested','BEGIN{BEGIN{print "inner"}print "outer"}print "run";'],
 ['sub-prefix','sub BEGIN{print "B"}sub UNITCHECK{print "U"}sub CHECK{print "C"}sub INIT{print "I"}sub END{print "E"}print "R";'],
 ['lexical','my $x;BEGIN{$x=7}CHECK{$x++}INIT{$x++}print $x;END{print $x}'],
 ['lexical-initializer','my $x=3;BEGIN{$x=7}END{print $x}print $x;'],
 ['lexical-block','{my $x=3;END{print $x}}print "R";'],
 ['void','BEGIN{print defined(wantarray)?"bad":"B";return}UNITCHECK{print defined(wantarray)?"bad":"U";return}CHECK{print defined(wantarray)?"bad":"C"}INIT{print defined(wantarray)?"bad":"I"}END{print defined(wantarray)?"bad":"E"}'],
 ['package','package P;BEGIN{$x=1}END{print $x}package Q;BEGIN{$x=2}END{print $x}'],
 ['begin-use','BEGIN{require A;A::f()}print "R";',{'lib/A.pm':'package A;BEGIN{print "B"}UNITCHECK{print "U"}CHECK{print "C"}INIT{print "I"}END{print "E"}sub f{print "F"}print "A";1;'}],
 ['runtime-require','print "R";require A;print "X";',{'lib/A.pm':'BEGIN{print "B"}UNITCHECK{print "U"}CHECK{print "bad"}INIT{print "bad"}END{print "E"}print "A";1;'}],
 ['use-order','use A;print "R";',{'lib/A.pm':'package A;BEGIN{print "B"}UNITCHECK{print "U"}CHECK{print "C"}INIT{print "I"}END{print "E"}sub import{print "import"}print "A";1;'}],
 ['no','no A qw(x y);print "R";',{'lib/A.pm':'package A;sub unimport{print join(":",@_)}print "A";1;'}],
 ['no-empty','no A ();print "R";',{'lib/A.pm':'package A;sub unimport{die "bad"}print "A";1;'}],
 ['no-missing','no A;print "R";',{'lib/A.pm':'package A;print "A";1;'}],
 ['no-twice','no A;no A;print "R";',{'lib/A.pm':'package A;sub unimport{print "N"}print "A";1;'}],
 ['end-require','END{require A;print "E"}print "R";',{'lib/A.pm':'BEGIN{print "B"}UNITCHECK{print "U"}END{print "X"}print "A";1;'}],
 ['end-die','END{print "E1"}END{die "bad\\n"}print "R";'],
 ['uncaught','END{print "E"}die "bad\\n";'],
 ['begin-die','END{print "E"}BEGIN{die "bad\\n"}print "bad";'],
 ['unitcheck-die','END{print "E"}UNITCHECK{print "U"}UNITCHECK{die "bad\\n"}CHECK{print "C"}print "bad";'],
 ['check-die','END{print "E"}CHECK{print "C"}CHECK{die "bad\\n"}print "bad";'],
 ['init-die','END{print "E"}INIT{die "bad\\n"}INIT{print "bad"}print "bad";'],
 ['caught-begin','eval{require A};print "caught:",$@;END{print "E"}',{'lib/A.pm':'BEGIN{die "bad\\n"}1;'}],
 ['caught-unitcheck','eval{require A};print "caught:",$@;END{print "E"}',{'lib/A.pm':'UNITCHECK{die "bad\\n"}1;'}],
 ['in-sub','sub f{my $x;BEGIN{$x=7}print defined($x)?$x:"undef"}f();f();'],
 ['end-in-sub','sub f{my $x=3;END{print defined($x)?$x:"undef"}}f();'],
 ['array-seed','my @a;BEGIN{push @a,7}print join(":",@a);END{print join(":",@a)}'],
];
export function reference(name,code,modules={}){
 const cwd=path.resolve('build/m29/reference',name);fs.mkdirSync(cwd,{recursive:true});fs.writeFileSync(path.join(cwd,'case.pl'),code);
 for(const [name,code] of Object.entries(modules)){const file=path.join(cwd,name);fs.mkdirSync(path.dirname(file),{recursive:true});fs.writeFileSync(file,code);}
 const r=spawnSync(perl,['-Ilib','case.pl'],{cwd,env,encoding:'utf8',timeout:5000});if(r.error)throw r.error;
 return {status:r.status,stdout:r.stdout,stderr:r.stderr};
}
if(process.argv[1]===new URL(import.meta.url).pathname){const records=cases.map(([name,code,modules])=>({name,code,modules,result:reference(name,code,modules)}));fs.writeFileSync('build/m29/reference.json',JSON.stringify(records,null,2)+'\n');for(const row of records)console.log(row.name,JSON.stringify(row.result));}
