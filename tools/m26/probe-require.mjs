// Reference-only cases. Source text is executed by the pinned Perl, never by
// a host-side interpreter used in the Z80 product. Keep raw results in build.
import fs from 'node:fs';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
const executable=path.resolve('build/m0/reference/perl-5.44.0/perl');
const directory=path.resolve('build/m26/reference-require');
const cases=[
 {name:'once',modules:{'A.pm':'print "load|"; 7;'},source:'print scalar(require A),"|",scalar(require A),"|",$INC{"A.pm"};'},
 {name:'scalar-false',modules:{'A.pm':'0;'},source:'eval {require A};print "error=",!!$@,";exists=",exists $INC{"A.pm"},";defined=",defined $INC{"A.pm"};'},
 {name:'list-false',modules:{'A.pm':'0;'},source:'my @a=require A;print "count=",scalar @a,";value=",join(",",@a);'},
 {name:'list-return',modules:{'A.pm':'(2,3);'},source:'my @a=require A;print join(",",@a);'},
 {name:'void-false',modules:{'A.pm':'0;'},source:'require A;print "unreachable";'},
 {name:'die-cache',modules:{'A.pm':'$main::n++;die "bad\\n";'},source:'eval {require A};print "error=",!!$@,";exists=",exists $INC{"A.pm"},";defined=",defined $INC{"A.pm"};eval {require A};print ";n=$n;reload=",$@;'},
 {name:'syntax-cache',modules:{'A.pm':'package A;sub f{3} !! invalid syntax ('},source:'eval {require A};print "error=",!!$@,";exists=",exists $INC{"A.pm"},";defined=",defined $INC{"A.pm"},";f=",A::f();'},
 {name:'false-keeps-effects',modules:{'A.pm':'package A;sub f{3}$main::n++;0;'},source:'eval {require A};print "error=",!!$@,";n=$n;f=",A::f();eval {require A};print ";n=$n";'},
 {name:'recursive',modules:{'A.pm':'print "A|";require B;1;','B.pm':'print "B|";print require A;1;'},source:'require A;print "|done";'},
 {name:'calling-package',modules:{'A.pm':'print __PACKAGE__,"|";$n=4;1;'},source:'package Foo;require A;print $n;'},
 {name:'module-package-does-not-leak',modules:{'A.pm':'package Bar;1;'},source:'package Foo;require A;print __PACKAGE__;'},
 {name:'main-inc-from-other-package',modules:{'A.pm':'1;'},source:'package Foo;require A;print exists $INC{"A.pm"},"|",exists $main::INC{"A.pm"};'},
 {name:'declared-before-use',modules:{'A.pm':'package A;sub import{print main::f();}1;'},source:'sub f{3}use A;print 4;'},
 {name:'use-order',modules:{'A.pm':'package A;print "load|";sub import{print "import:",join(",",@_),"|",scalar caller,"|";}1;'},source:'package Foo;print "body|";use A "x",3;print "done";'},
 {name:'use-empty-import',modules:{'A.pm':'package A;print "load|";sub import{print "bad";}1;'},source:'use A ();print "done";'},
 {name:'use-missing-import',modules:{'A.pm':'print "load|";1;'},source:'use A;print "done";'},
 {name:'use-twice',modules:{'A.pm':'package A;print "load|";sub import{print "import|";}1;'},source:'use A;use A;print "done";'},
 {name:'require-no-import',modules:{'A.pm':'package A;sub import{print "bad";}1;'},source:'require A;print "done";'},
 {name:'use-arg-before-main-execution',modules:{'A.pm':'package A;sub import{print defined $_[1]?$_[1]:"undef";}1;'},source:'my $x=3;use A $x;print $x;'},
 {name:'module-return',modules:{'A.pm':'return 7;print "bad";'},source:'print scalar require A;'},
 {name:'module-caller',modules:{'A.pm':'print join("|",caller);1;'},source:'package Foo;\nrequire A;'},
 {name:'inc-manual-true',modules:{'A.pm':'print "bad";1;'},source:'$INC{"A.pm"}=1;print require A;'},
 {name:'inc-manual-false',modules:{'A.pm':'print "loaded";1;'},source:'$INC{"A.pm"}=0;eval {require A};print "|",$@;'},
 {name:'inc-manual-undef',modules:{'A.pm':'print "bad";1;'},source:'$INC{"A.pm"}=undef;eval {require A};print $@;'},
 {name:'string-path',modules:{'A.pm':'print "load|";1;'},source:'require "A.pm";print $INC{"A.pm"};'},
];
fs.mkdirSync(directory,{recursive:true});
const results=[];
for(const c of cases){
 const cwd=path.join(directory,c.name);fs.mkdirSync(path.join(cwd,'lib'),{recursive:true});
 for(const [name,text] of Object.entries(c.modules)){const file=path.join(cwd,'lib',name);fs.mkdirSync(path.dirname(file),{recursive:true});fs.writeFileSync(file,text);}
 fs.writeFileSync(path.join(cwd,'main.pl'),c.source);
 const r=spawnSync(executable,['-Ilib','main.pl'],{cwd,encoding:'utf8'});
 if(r.error)throw r.error;
 results.push({...c,status:r.status,stdout:r.stdout,stderr:r.stderr});
}
fs.writeFileSync(path.join(directory,'results.json'),JSON.stringify(results,null,2)+'\n');
for(const r of results)console.log(r.name,JSON.stringify({status:r.status,stdout:r.stdout,stderr:r.stderr}));
