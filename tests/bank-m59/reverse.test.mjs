import test from 'node:test';import assert from 'node:assert/strict';
import{ExecutionSession,imageText,metadata,source,run,s}from'../bank-b6/fixture.mjs';
import{reference}from'../../tools/m41/reference.mjs';
import{checkBankOwnership}from'../../tools/shared/bank-inspect.mjs';
for(const[name,code]of[
 ['list','print reverse(1,2,3,4);'],
 ['array','my@x=(1,2,3);my@y=reverse@x;print @y,":",@x;'],
 ['aliases','my@x=(1,2,3);for(reverse@x){$_+=10}print@x;'],
 ['scalar','my$x=reverse("ab","cd");print$x;'],
 ['dynamic','sub f{reverse("ab","cd")}print scalar(f()),":",f();'],
 ['singleton','print reverse("abc");print scalar reverse("abc");'],
 ['empty-list','$_="abc";my@x=reverse();print scalar@x;'],
 ['empty-scalar','$_="abc";print scalar reverse();'],
 ['number','print scalar reverse(123);'],
 ['unicode','my$x="a".chr(0x10428).chr(233);my$y=reverse$x;while(length$y){print ord($y),":";substr($y,0,1)="";}'],
 ['bytes','my$x=chr(0x10428)."a";BEGIN{$^H|=8}my$y=reverse$x;print utf8::is_utf8($y)?1:0,":",unpack("H*",$y);'],
 ['nul','my$x=reverse("a".chr(0)."b");print unpack("H*",$x);'],
 ['page','my$x=("a"x4095)."bc";my$y=reverse$x;print length($y),":",substr($y,0,4);'],
 ['stack-page','my@x=(1..1030);my@y=reverse@x;print scalar(@y),":",$y[0],":",$y[1029];'],
 ['undef','BEGIN{${^WARNING_BITS}="U"x21}my$x;my$y=reverse("a",$x,"b");print$y;'],
 ['warning-hook','$SIG{__WARN__}=sub{print $_[0]};BEGIN{${^WARNING_BITS}="U"x21}my$x;my$y=reverse("a",$x,"b");print$y;'],
])test('M59 reverse '+name,async()=>{
 const p=reference('m59-reverse-'+name,code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:250000000}),r=run(a);
 assert.equal(r.exitCode===0,p.status===0,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
