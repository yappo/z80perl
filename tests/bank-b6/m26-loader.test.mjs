import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
import {ExecutionSession,imageText,metadata,source,run} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const cases=[
 ['qualified-module','use Foo::Bar;my $file="Baz.pm";print require $file;print $INC{"Foo/Bar.pm"};',{'lib/Foo/Bar.pm':'package Foo::Bar;sub import{print $_[0],":";}1;','lib/Baz.pm':'7;'}],
 ['use-parenthesized-args','use A (1,2);',{'lib/A.pm':'package A;sub import{print join(":",@_);}1;'}],
 ['use-inside-sub','my $other=8;sub f{my $n=3;use A $n;print $n;} f();',{'lib/A.pm':'package A;sub import{print defined $_[1]?$_[1]:"undef";}1;'}],
 ['return-in-loop','print require A;',{'lib/A.pm':'for my $x(1,2){local $n=8;return $x+6;}0;'}],
 ['return-in-sort','print require A;',{'lib/A.pm':'my @x=sort {return $a<=>$b} (3,1,2);join("",@x);'}],
 ['use-earlier-capture','my $n=3;sub f{$n}use A;print f();',{'lib/A.pm':'package A;sub import{print defined main::f()?"bad":"undef";}1;'}],
 ['quoted-path','require q{A.pm};require qq{B.pm};',{'lib/A.pm':'print "A";1;','lib/B.pm':'print "B";1;'}],
 ['trailing-path','@INC=("lib/");require A;print $INC{"A.pm"};',{'lib/A.pm':'print "A";1;'}],
 ['local-closure','my $n=2;my $f=sub{++$n};$g=1;{local $g=9;require A;print $f->(),$g;}print $g,$n;',{'lib/A.pm':'$g++;1;'}],
 ['nested-caller','package Foo;sub f{require A;}package Bar;Foo::f();',{'lib/A.pm':'package Other;print scalar caller,":",scalar caller(1),":",defined caller(2)?1:0;1;'}],
 ['nested-use','use A;print "run";',{'lib/A.pm':'package A;use B;sub import{print "A";}1;','lib/B.pm':'package B;sub import{print "B";}1;'}],
 ['module-sub-return','print require A;',{'lib/A.pm':'sub f{return 3}f()+4;'}],
 ['import-prototype','use A;print FOO;print FOO();',{'lib/A.pm':'package A;sub value(){return 7}sub import{*{"main::FOO"}=\\&value;}1;'}],
 ['constant-copy','use A;sub update {$_[0]=9}update(FOO);print FOO;',{'lib/A.pm':'package A;sub value(){7}sub import{*{"main::FOO"}=\\&value;}1;'}],
 ['reload-source','require A;delete $INC{"A.pm"};require A;print $n;',{'lib/A.pm':'$n++;1;'}],
 ['use-package-caller','package Foo;\nuse A;print __PACKAGE__;',{'lib/A.pm':'package A;sub import{print join(":",caller),"|";}1;'}],
 ['once','print require A,"|",require A,"|",$INC{"A.pm"};',{'lib/A.pm':'print "load|";7;'}],
 ['list','my @a=require A;print join(",",@a);',{'lib/A.pm':'(2,3);'}],
 ['nested','require A;print "done";',{'lib/A.pm':'print "A|";require B;1;','lib/B.pm':'print "B|",require A;1;'}],
 ['package','package Foo;require A;print $n,"|",__PACKAGE__;',{'lib/A.pm':'print __PACKAGE__,"|";$n=4;package Bar;1;'}],
 ['defined-inc','$INC{"A.pm"}=0;print require A;',{'lib/A.pm':'print "bad";1;'}],
 ['path','@INC=("missing","other");require "A.pm";require "./B.pm";print $INC{"A.pm"};',{'other/A.pm':'print "A";1;','./B.pm':'print "B";1;'}],
 ['return','print require A;',{'lib/A.pm':'return 7;print "bad";'}],
 ['caller','package Foo;\nrequire A;',{'lib/A.pm':'print join("|",caller);1;'}],
 ['use','print "run|";use A "x",3;',{'lib/A.pm':'package A;print "load|";sub import{print join(",",@_),"|",scalar caller;}1;'}],
 ['use-empty','use A ();print "run";',{'lib/A.pm':'package A;print "load|";sub import{print "bad";}1;'}],
 ['use-missing','use A;print "run";',{'lib/A.pm':'print "load|";1;'}],
 ['use-twice','use A;use A;print "run";',{'lib/A.pm':'package A;print "load|";sub import{print "import|";}1;'}],
 ['use-before-init','my $x=3;use A $x;print $x;',{'lib/A.pm':'package A;sub import{print defined $_[1]?$_[1]:"undef";}1;'}],
 ['use-earlier-sub','sub f{3}use A;print 4;',{'lib/A.pm':'package A;sub import{print main::f();}1;'}],
 ['use-import-code','use A;print foo(4);',{'lib/A.pm':'package A;sub import{*{"main::foo"}=sub{$_[0]+2};}1;'}],
 ['use-constant','use A;print FOO+2;',{'lib/A.pm':'package A;sub value(){7}sub import{*{"main::FOO"}=\\&value;}1;'}],
];
const perl=path.resolve('build/m0/reference/perl-5.44.0/perl');
for(const [name,code,modules] of cases)test('M26 '+name,async()=>{
 const cwd=path.resolve('build/m26/loader-reference',name);fs.mkdirSync(cwd,{recursive:true});
 for(const [name,text] of Object.entries(modules)){const file=path.join(cwd,name);fs.mkdirSync(path.dirname(file),{recursive:true});fs.writeFileSync(file,text);}
 fs.writeFileSync(path.join(cwd,'case.pl'),code);
 const ref=spawnSync(perl,['-Ilib','case.pl'],{cwd,encoding:'utf8'});assert.equal(ref.status,0,ref.stderr);
 const session=await ExecutionSession.create(metadata,imageText,[source(code),...Object.entries(modules).map(([name,text])=>({...source(text,name),kind:'module'}))]);
 const result=run(session);fs.writeFileSync(path.join(cwd,'z80.json'),JSON.stringify(result,null,2));assert.equal(result.stdout,ref.stdout,result.stderr);assert.equal(result.status,'normal',result.stderr);
 assert.deepEqual(checkBankOwnership(session.memory,session.image.kernel.symbols,{machineRoots:true}).problems,[]);
});
for(const [name,code,modules,marker] of [
 ['require','my $n=2;my $f=sub{++$n};require A;print $f->();',{'lib/A.pm':'print "ready";require B;1;','lib/B.pm':'print "B";1;'},'ready'],
 ['use-import','use A;print FOO;',{'lib/A.pm':'package A;sub value(){7}sub import{print "ready";*{"main::FOO"}=\\&value;}1;'},'ready'],
 ['reloaded','require A;delete $INC{"A.pm"};require A;print $n;',{'lib/A.pm':'$n++;print "ready";1;'},'readyready'],
])test('M26 snapshot during '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code),...Object.entries(modules).map(([name,text])=>({...source(text,name),kind:'module'}))]);
 a.start();a.machine.advance(150_000_000,m=>Buffer.from(m.stdout).toString()===marker);assert.equal(a.machine.done,false);a.pause();run(a,'boundary');
 const b=await ExecutionSession.restore(metadata,imageText,await a.save());
 const ra=run(a),rb=run(b);assert.equal(rb.status,'normal',rb.stderr);assert.equal(rb.stdout,ra.stdout);assert.equal(rb.tstates,ra.tstates);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());
 assert.deepEqual(checkBankOwnership(b.memory,b.image.kernel.symbols,{machineRoots:true}).problems,[]);
 const modulesSeen=rb.input.associations.filter(r=>rb.input.sources[r.inputIndex].kind==='module');assert.ok(modulesSeen.length>=1);
 if(name==='reloaded')assert.equal(modulesSeen.length,2);
});
for(const code of ['use A 1;','use 5;','require 5;'])test('M26 rejects deferred version/pragma syntax '+code,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code),{...source('print "bad";1;','lib/A.pm'),kind:'module'}]);const r=run(a);assert.equal(r.status,'abnormal');assert.equal(r.stdout,'');assert.deepEqual(checkBankOwnership(a.memory,a.image.kernel.symbols,{machineRoots:true}).problems,[]);
});
test('M26 a loaded source retains diagnostics and its own filename',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source('require A;'),{...source('package A;\nmy ;','lib/A.pm'),kind:'module'}]);const r=run(a);assert.equal(r.exitCode,29);assert.equal(r.stderr,'Z80 syntax error at lib/A.pm line 2.\nCompilation failed in require at case.pl line 1.\n');
 assert.deepEqual(checkBankOwnership(a.memory,a.image.kernel.symbols,{machineRoots:true}).problems,[]);
});
test('M26 public multi-module example agrees in the CLI and browser session',async()=>{
 const inputs=[['modules.pl','run'],['lib/Counter.pm','module'],['lib/Answers.pm','module']].map(([name,kind])=>({name,kind,bytes:fs.readFileSync('examples/m26/'+name)}));
 const a=await ExecutionSession.create(metadata,imageText,inputs),r=run(a);assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,'Counter:5:42\nlib/Counter.pm:lib/Answers.pm\n');
 const {ExecutionSession:BrowserSession}=await import('../../build/web/session.mjs');const b=await BrowserSession.create(metadata,imageText,inputs);assert.deepEqual(run(b),r);
 const cli=spawnSync(process.execPath,['tools/bank/cli.mjs','examples/m26/modules.pl','--module','lib/Counter.pm=examples/m26/lib/Counter.pm','--module','lib/Answers.pm=examples/m26/lib/Answers.pm'],{encoding:'utf8'});assert.equal(cli.status,0,cli.stderr);assert.equal(cli.stdout,r.stdout);
 assert.deepEqual(checkBankOwnership(a.memory,a.image.kernel.symbols,{machineRoots:true}).problems,[]);
});

test('M26 an absent module reached by use terminates once and releases temporary paths',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source('use Missing;')]);const r=run(a);assert.equal(r.exitCode,39);assert.equal(r.stderr,"Can't locate requested module in @INC at case.pl line 1.\nBEGIN failed--compilation aborted at case.pl line 1.\n");assert.deepEqual(checkBankOwnership(a.memory,a.image.kernel.symbols,{machineRoots:true}).problems,[]);
});

test('M29 no loads a module without requiring an unimport method',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source('no A;'),{...source('print "loaded";1;','lib/A.pm'),kind:'module'}]);const r=run(a);assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,'loaded');assert.deepEqual(checkBankOwnership(a.memory,a.image.kernel.symbols,{machineRoots:true}).problems,[]);
});
