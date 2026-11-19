import test from 'node:test';import assert from 'node:assert/strict';
import{ExecutionSession,imageText,metadata,source,run,s}from'../bank-b6/fixture.mjs';
import{reference}from'../../tools/m41/reference.mjs';
import{checkBankOwnership}from'../../tools/shared/bank-inspect.mjs';
for(const[name,code]of[
 ['ascii','my$x="aBc_9";print uc $x,":",$x;'],
 ['empty','print "[",uc(""),"]";'],
 ['default','$_="abc";print uc(),":",uc;'],
 ['precedence','print uc "ab",":","cd";'],
 ['number','print uc(123);'],
 ['byte','my$x=chr(233).chr(223).chr(255)."a";print unpack("H*",uc$x);'],
 ['unicode','my$x="a".chr(233).chr(223).chr(64259).chr(0x10428);utf8::upgrade($x);my$y=uc$x;while(length$y){print ord($y),":";substr($y,0,1)="";}'],
 ['utf8-flag','my$x="abc";utf8::upgrade($x);my$y=uc$x;print utf8::is_utf8($y),":",$y;'],
 ['bytes','my$x=chr(0x10428)."a";BEGIN{$^H|=8}my$y=uc$x;print utf8::is_utf8($y)?1:0,":",unpack("H*",$y);'],
 ['nul','print unpack("H*",uc("a".chr(0)."b"));'],
 ['page','my$x=("a"x4095)."z";my$y=uc$x;print length($y),":",substr($y,4093),":",substr($x,4093);'],
 ['undef','BEGIN{${^WARNING_BITS}="U"x21}my$x;print uc($x);'],
 ['warning-hook','$SIG{__WARN__}=sub{print $_[0]};BEGIN{${^WARNING_BITS}="U"x21}my$x;print uc($x);'],
 ['core','print CORE::uc("abc");'],
])test('M59 uppercase '+name,async()=>{
 const p=reference('m59-uc-'+name,code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000}),r=run(a);
 assert.equal(r.exitCode===0,p.status===0,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
