import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m37/reference.mjs';
const cases=[
 ['array','my @a=(1,"x",3);print "<@a>";'],
 ['empty','my @a;print "<@a>";'],
 ['separator',String.raw`my @a=(1,2,3);$"="-"; print "@a"; {local $"=":";print "@a"}print "@a";`],
 ['braced','my @a=(1,2);print "x@{a}y";'],
 ['strict-diagnostic',String.raw`my @wrong=("cat","dog");print "Unknown 'strict' tag(s) '@wrong'";`],
 ['qualified','@A::a=(1,2);print "@A::a";'],
 ['regex','my @a=("a","b"); print "a b" =~ /@a/?1:0;'],
 ['copies','my @a=(1,2);my $s="@a";$a[0]=3;print $s,":@a";'],
];
for(const [name,code] of cases)test('M37 interpolation '+name,async()=>{
 const ref=reference('quote-'+name,code);assert.equal(ref.status,0,ref.stderr);
 const session=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:150_000_000});const r=run(session);
 assert.equal(r.status,'normal',JSON.stringify({stderr:r.stderr,phase:r.phase,exit:r.exitCode}));assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(session.memory,s,{machineRoots:true}).problems,[]);
});
