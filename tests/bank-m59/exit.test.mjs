import test from 'node:test';import assert from 'node:assert/strict';
import{ExecutionSession,imageText,metadata,source,run,s}from'../bank-b6/fixture.mjs';
import{reference}from'../../tools/m41/reference.mjs';
import{checkBankOwnership}from'../../tools/shared/bank-inspect.mjs';
for(const[name,code,modules]of[
 ['default','END{print "E:$?"}print"B";exit;print"bad";'],
 ['value','END{print "E:$?"}exit 300;'],
 ['negative','END{print "E:$?"}exit -1;'],
 ['wrap','END{print "E:$?"}exit 65537;'],
 ['fraction','END{print "E:$?"}exit(3.9);'],
 ['core','END{print "E:$?"}CORE::exit(2);'],
 ['parentheses','END{print "E:$?"}exit();'],
 ['eval','END{print "E:$?"}eval{exit 3};print"bad";'],
 ['sub','END{print "E:$?"}sub f{exit 3}f();print"bad";'],
 ['end-change','END{print "A:$?"}END{exit 2}END{print "B:$?"}print"M";exit 3;'],
 ['status-end','END{print "E:$?";$?=7}exit 300;'],
 ['normal-status','END{print "E:$?"}$?=9;print "B:$?";'],
 ['status-local','END{print "E:$?"}$?=7;{local $?=9;print $?}print $?;'],
 ['exit-local','END{print "E:$?"}{local $?=9;exit 3}'],
 ['reference','my$r=\\$?;$$r=513;print $?;'],
 ['status-normalize','$?=-1;print "$?:";$?=65537;print $?;'],
 ['destroy-status','$?=9;{package X;sub DESTROY{$?=7}}{my$o=bless{},"X"}print $?;'],
 ['destroy-exit','END{print "E:$?"}{package X;sub DESTROY{exit 7}}{my$o=bless{},"X"}print"bad";'],
 ['begin','END{print "E:$?"}BEGIN{exit 3}print"bad";'],
 ['begin-order','BEGIN{exit 3}END{print"bad"}'],
 ['require','END{print "E:$?"}eval{require X};print"bad";',{'lib/X.pm':'exit 4;1;'}],
 ['use','END{print "E:$?"}use X;print"bad";',{'lib/X.pm':'exit 4;1;'}],
 ['string-eval','END{print "E:$?"}eval q{exit 5};print"bad";'],
 ['global-destroy-exit','$|=1;END{print "E:$?"}package A;sub DESTROY{print"D";exit 7}package main;$o=bless{},"A";'],
 ['global-destroy-status','END{print "E:$?"}package A;sub DESTROY{$?=7}package main;$o=bless{},"A";'],
 ['compile-phases','CHECK{print"C"}UNITCHECK{print"U"}END{print"E:$?"}BEGIN{exit 3}'],
 ['nested-module','END{print "E:$?"}eval{require X};print"bad";',{'lib/X.pm':'require Y;1;','lib/Y.pm':'exit 6;1;'}],
 ['comma-expression','END{print "E:$?"}exit(scalar(1,2));'],
 ['comma-precedence','END{print "E:$?"}exit 1,2;'],
 ['warning','BEGIN{${^WARNING_BITS}="U"x21}my$x;END{print "E:$?"}exit $x;'],
])test('M59 exit/status '+name,async()=>{
 const p=reference('m59-exit-'+name,code,modules),inputs=[source(code),...Object.entries(modules??{}).map(([n,c])=>({...source(c,n),kind:'module'}))];
 const a=await ExecutionSession.create(metadata,imageText,inputs,{maxTstates:180000000}),r=run(a);
 assert.equal(r.exitCode,p.status,JSON.stringify({stdout:r.stdout,stderr:r.stderr,status:r.status}));assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});

for(const form of ['exit(1,2)','exit((1,2))','uc((1,2))','lc(1,2)'])test('M59 builtin rejects multiple arguments '+form,async()=>{
 const code='print "bad";'+form+';',p=reference('m59-exit-many',code);assert.notEqual(p.status,0);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:100000000}),r=run(a);assert.equal(r.exitCode,29);assert.equal(r.stdout,'');assert.match(r.stderr,/Z80 syntax error/);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
