import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const cases=[
 ['default',String.raw`$_="abc\n";print chomp,":",$_;`],
 ['scalar',String.raw`my$x="abc\n\n";print chomp($x),":",length($x),":",chomp($x),":",$x;`],
 ['list',String.raw`my$a="a\n";my$b="b";print chomp($a,$b),":",$a,":",$b;`],
 ['array',String.raw`my@a=("a\n","b\n","c");print chomp(@a),":",join(",",@a);`],
 ['hash',String.raw`my%h=(a=>"a\n",b=>"b\n");print chomp(%h),":",$h{a},":",$h{b};`],
 ['separator',String.raw`$/="end";my$x="oneend";print chomp($x),":",$x;`],
 ['paragraph',String.raw`$/="";for my$x ("a\n\n","abc","\n\n",""){print chomp($x),":",$x,";"}`],
 ['slurp',String.raw`$/=undef;my$x="x\n";print chomp($x),":",length($x);`],
 ['record',String.raw`$/=\3;my$x="x\n";print chomp($x),":",length($x);`],
 ['unicode',String.raw`$/=chr(0x100);my$x="abc".$/;print chomp($x),":",$x,":",length($x);`],
 ['mixed',String.raw`$/=chr(0xe9);my$x=chr(0x100).$/;print chomp($x),":",length($x),":",ord($x);`],
 ['bytes-target',String.raw`$/=chr(0x100);substr($/,0,1)=chr(0xe9);my$x="abc".chr(0xe9);print chomp($x),":",$x;`],
 ['alias',String.raw`my$x="abc\n";sub f{chomp($_[0])}print f($x),":",$x;`],
 ['substr',String.raw`my$x="abc\nXYZ";print chomp(substr($x,0,4)),":",$x;`],
];
for(const[name,code]of cases)test('M59 chomp '+name,async()=>{
 const p=reference('m59-chomp-'+name,code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000});
 const r=run(a);assert.equal(r.stdout,p.stdout,r.stderr);assert.equal(r.stderr,p.stderr);assert.equal(r.exitCode===0,p.status===0);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
