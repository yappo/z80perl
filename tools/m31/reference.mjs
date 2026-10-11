import fs from 'node:fs';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
export const perl=path.resolve('build/m0/reference/perl-5.44.0/perl');
const env=Object.fromEntries(Object.entries(process.env).filter(([k])=>!k.startsWith('PERL')));
export const cases=[
 ['list-slice-empty','my @a;my @b=(@a)[0,1];print scalar @b;my @c=(())[0,1];print scalar @c;'],
 ['list-slice-missing','sub f{$_[0]=7}my $x=2;f(($x)[3]);print $x;'],

 ['parent-updates','my $x=1;++($x);($x)++;($x)+=2;print $x;'],
 ['parent-reference','my $x=1;my $r=\\($x);$$r=7;print $x;'],
 ['repeat-scalar-array','my @a=(2,3);my @b=@a x 2;my @c=(@a)x2;print @b,":",@c;'],
 ['repeat-nested','my @a=((2)x2)x2;print @a;'],

 ["public-example",fs.readFileSync("examples/m31/basic-syntax.pl","utf8")],
 ['do-module-return','require A;print "E";',{'lib/A.pm':'my $x=do{return 1};die "bad";'}],
 ['do-module-caller','require A;',{'lib/A.pm':'sub f{do{my @a=caller(0);my @b=caller(1);print $a[3],":",$b[3]}}f();1;'}],
 ['do-eval-error','eval{die "first\\n"};my $x=do{2};print $@,$x;'],
 ['do-nested-return','sub f{do{do{return (2,3)}};9}print f();'],
 ['do-empty-alias','sub f{$_[0]=7}f(scalar do{});'],
 ['slice-duplicates','my @a=(1,2);@a[0,0]=(7,8);print @a;'],
 ['slice-hole','sub f{$_[0]=7}my @a;f((@a)[3]);'],
 ['slice-foreach','my @a=(1,2);for(@a[0,3]){$_=7}print @a[0,3];'],
 ['slice-readonly','sub f{$_[0]=7}f((1,2)[0]);'],
 ['repeat-qw','print qw(a b) x 2;'],
 ['repeat-zero','my $n=0;sub f{$n++;return (2,3)}my @a=(f())x0;print $n,scalar @a;'],
 ['repeat-negative-list','my @a=(1,2)x-1;print scalar @a;'],
 ['cfor-die','our $x=1;eval{for(my $i=0;$i<2;$i++){local $x=7;die "x\\n"}};print $x,$@;'],
 ['local-slice-die','my @a=(1);eval{local @a[0,3]=(7,8);die "x\\n"};print @a,scalar @a;'],
 ['draft-revisit','my $x=1+do{BEGIN{print "B"}2};print $x;'],

 ['do-alias','sub f{$_[0]=7}my $x=2;f(do{$x});print $x;'],
 ['do-list-alias','my $x=2;for(do{$x}){$_=7}print $x;'],
 ['do-hole-alias','sub f{$_[0]=7}my @a;f(do{$a[2]});print @a[2];'],
 ['do-list-hole-alias','sub f{$_[0]=7;$_[1]=8}my @a;f(do{($a[2],$a[3])});print @a[2,3];'],

 ['local-hslice','my %h=("a",1);{local @h{"a","b"}=(2,3);print @h{"a","b"}}print $h{"a"},exists $h{"b"};'],
 ['local-aslice','my @a=(1,2);{local @a[0,3]=(7,8);print @a[0,3],scalar @a}print @a,scalar @a;'],
 ['local-array-alias','my @a=(1);my $r=\\$a[0];{local $a[0]=7;print $$r,$a[0]}print $a[0];'],

 ['range-ascii','print join(":","a".."d");print join(":","Y".."AB");print join(":","a8".."b1");'],
 ['range-leading-zero','print join(":","08".."11");print join(":","z".."a");'],

 ['range-int','print join(":",-2..2);my @a=(3..1);print scalar @a;print 32766..32767;'],
 ['range-loop','my $s=0;for(1..4){$s+=$_}print $s;'],
 ['range-slice','my @a=(1..5);print @a[1..3];'],
 ['range-order','my $i=2;print $i++..++$i;print $i;'],
 ['repeat-assign','my $s="ab";print $s x=3;my @a=("c");my $i=0;$a[$i++]x=2;print @a,$i;'],

 ['repeat-string','print "ab" x 3;print "x" x 0;print "x" x -1;'],
 ['repeat-list','my @a=(2,3)x3;print @a;print scalar((2,3)x3);'],
 ['repeat-single','my @a=(4)x3;print @a;my @b=4 x 3;print scalar @b,":",@b;'],
 ['repeat-context','sub f{return (2,3)}print (f()) x 2;print f() x 2;'],
 ['repeat-alias','sub f{$_[0]=7}my $x=2;f(($x)x2);print $x;'],

 ['list-slice','print((2,3,4)[2,0,-1]);print scalar((2,3)[0,1]);'],
 ['list-slice-arg','sub f{$_[0]=7}my $x=2;f(($x,3)[0]);print $x;'],
 ['ref-aslice','my $r=[2,3];print @{$r}[1,0];@{$r}[0,2]=(7,8);print @{$r};'],
 ['ref-hslice','my $r;@{$r}{"a","b"}=(2,3);print @{$r}{"b","a"},ref($r);'],
 ['slice-empty','my @a=(2,3);my @i;print scalar @a[@i];print @a[@i];print "E";'],

 ['aslice','my @a=(2,3,4);print @a[2,0,-1];print scalar @a[0,1];'],
 ['aslice-write','my @a=(2,3);@a[1,0]=(7,8);print @a;'],
 ['aslice-arg','sub f{$_[0]=7;$_[1]=8}my @a=(2);f(@a[0,3]);print @a[0,3],scalar @a;'],
 ['aslice-order','my @a=(2,3);my $n=0;@a[$n++,$n++]=(7,8);print @a,$n;'],
 ['hslice','my %h=("a",2,"b",3);print @h{"b","a"};print scalar @h{"a","b"};'],
 ['hslice-write','my %h;@h{"a","b"}=(2,3);print @h{"a","b"};'],
 ['hslice-arg','sub f{$_[0]=7}my %h;f(@h{"a"});print $h{"a"};'],

 ['do-while','my $n=0;do{print $n++}while $n<3;do{print "X"}while 0;'],
 ['do-until','my $n=0;do{print $n++}until $n==3;'],
 ['do-outer-next','for(my $i=0;$i<3;$i++){do{next if $i==1;print $i}while 0;print "E"}'],
 ['do-scalar','my $x=do{my $y=2;$y+3};print $x;'],
 ['do-list','my @a=do{(2,3)};print @a;'],
 ['do-empty','print defined scalar do{};my @a=do{};print scalar @a;'],
 ['do-if','my @a=do{if(1){(2,3)}else{4}};print @a;'],
 ['do-return','sub f{my $x=do{return (2,3)};return 4}print f();'],
 ['do-context','sub f{print defined(wantarray)?wantarray?"L":"S":"V";return (2,3)}sub g{my $x=do{return f()}}print g();'],
 ['do-wantarray','sub f{my $x=do{print wantarray?"L":"S";1};return 2}print f();'],
 ['do-die','eval{my $x=do{die "bad\\n"}};print $@;'],
 ['do-caller','sub f{my $x=do{my @a=caller(0);print $a[3];1};return 2}print f();'],
 ['do-loop-control','for(my $i=0;$i<3;$i++){my $x=do{next if $i==1;last if $i==2;7};print $x}'],
 ['do-nested','my $x=do{my $y=do{(2,3)};$y+1};print $x;'],
 ['do-local','our $x=1;print do{local $x=2;$x},$x;'],
 ['bare-call','sub add{$_[0]+$_[1]}print add 2,3;'],
 ['bare-empty','sub f{print "F"}f;f();'],
 ['bare-nested','sub f{$_[0]+1}sub g{$_[0]*2}print f g 3;'],
 ['logic-assign','my $x;print $x//=2;print $x||=3;print $x&&=4;print $x;'],
 ['logic-short','my $x=0;my $n=0;$x&&=++$n;$x||=++$n;$x//=++$n;print $x,$n;'],
 ['logic-left-once','my @a=(0,2);my $i=0;$a[$i++]||=7;$a[$i++]&&=9;print @a,$i;'],
 ['logic-context','my $x;sub f{return (3,4)}$x//=f();print $x;'],
 ['cfor','for(my $i=0;$i<3;$i++){print $i}print defined($i)?"bad":"U";'],
 ['cfor-next','for(my $i=0;$i<5;$i++){next if $i==1;last if $i==3;print $i}'],
 ['cfor-redo','my $r=0;for(my $i=0;$i<2;$i++){print $i;if(!$r){$r=1;redo}}'],
 ['cfor-empty','my $i=0;for(;;){print $i++;last if $i==3}'],
 ['cfor-scope','my $i=8;for(my $i=0;$i<2;$i++){my $i=4;print $i}print $i;'],
 ['cfor-nested','for(my $i=0;$i<2;$i++){for(my $j=0;$j<2;$j++){print $i,$j}}'],
 ['cfor-local','our $x=9;for(local $x=0;$x<2;$x++){print $x}print $x;'],
 ['foreach-default','for(1,2,3){print $_}'],
];
export function reference(name,code,modules={}){
 const cwd=path.resolve('build/m31/reference',name);fs.mkdirSync(cwd,{recursive:true});fs.writeFileSync(path.join(cwd,'case.pl'),code);
 for(const [name,code] of Object.entries(modules)){const file=path.join(cwd,name);fs.mkdirSync(path.dirname(file),{recursive:true});fs.writeFileSync(file,code);}
 const r=spawnSync(perl,['-Ilib','case.pl'],{cwd,env,encoding:'utf8',timeout:5000});if(r.error)throw r.error;return {status:r.status,stdout:r.stdout,stderr:r.stderr};
}
