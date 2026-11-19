import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const cases=[
 ['default',String.raw`$_="abc";print chop,":",$_;`],
 ['default-call',String.raw`$_="abc";print chop(),":",$_;`],
 ['precedence',String.raw`my$a="ab";my$b="cd";my$r=chop $a,$b;print $r,":",$a,":",$b;`],
 ['scalar',String.raw`my$x="abc\n";print chop($x),":",$x;`],
 ['list',String.raw`my$a="ab";my$b="cd";print chop($a,$b),":",$a,":",$b;`],
 ['array',String.raw`my@a=("ab","cd","ef");print chop(@a),":",join(",",@a);`],
 ['hash',String.raw`my%h=(a=>"ax",b=>"bx");print chop(%h),":",$h{a},":",$h{b};`],
 ['separator-ignored',String.raw`$/=undef;my$x="abc";print chop($x),":",$x;`],
 ['unicode',String.raw`my$x="abc".chr(0x100);my$r=chop($x);print ord($r),":",length($r),":",$x;`],
 ['multichar',String.raw`my$x=chr(0x100).chr(0x1f600);my$r=chop($x);print ord($r),":",length($r),":",ord($x);`],
 ['bytes',String.raw`BEGIN{$^H|=8}my$x=chr(0x100);my$r=chop($x);print unpack("H*",$r),":",unpack("H*",$x);`],
 ['page',String.raw`my$x=("a"x4095).chr(0x100);my$r=chop($x);print ord($r),":",length($x),":",substr($x,-1);`],
 ['numeric',String.raw`my$x=123;print chop($x),":",$x;`],
 ['empty',String.raw`my$x="";my$r=chop($x);print defined($r),":",length($r),":",length($x);`],
 ['undef',String.raw`my$x;my$r=chop($x);print defined($x)?"D":"U",":",defined($r)?"D":"U",":",length($r);`],
 ['empty-array',String.raw`my@a;my$r=chop(@a);print defined($r)?"D":"U";`],
 ['empty-last',String.raw`my@a=("ab","");print length(chop(@a)),":",join(",",@a);`],
 ['alias',String.raw`my$x="abc";sub f{chop($_[0])}print f($x),":",$x;`],
 ['substr',String.raw`my$x="abcXYZ";print chop(substr($x,0,3)),":",$x;`],
 ['core',String.raw`my$x="abc";print CORE::chop($x),":",$x;`],
 ['readonly',String.raw`sub f{eval{chop($_[0])};print $@;}f("abc");`],
 ['nested',String.raw`my$a="abc";my$b="def\n";print chop($a),":",chomp($b),":",$a,":",$b;`],
];
for(const[name,code]of cases)test('M59 chop '+name,async()=>{
 const p=reference('m59-chop-'+name,code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000});
 const r=run(a);assert.equal(r.stdout,p.stdout,r.stderr);assert.equal(r.stderr,p.stderr);assert.equal(r.exitCode,p.status);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
