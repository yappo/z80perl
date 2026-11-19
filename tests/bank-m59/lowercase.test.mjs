import test from 'node:test';import assert from 'node:assert/strict';
import{ExecutionSession,imageText,metadata,source,run,s}from'../bank-b6/fixture.mjs';
import{reference}from'../../tools/m41/reference.mjs';
import{checkBankOwnership}from'../../tools/shared/bank-inspect.mjs';
for(const[name,code]of[
 ['ascii','my$x="aBc_9";print lc $x,":",$x;'],
 ['empty','print "[",lc(""),"]";'],
 ['default','$_="abc";print lc(),":",lc;'],
 ['precedence','print lc "ab",":","cd";'],
 ['number','print lc(123);'],
 ['byte','my$x=chr(233).chr(223).chr(255)."a";print unpack("H*",lc$x);'],
 ['unicode','my$x="a".chr(201).chr(304).chr(0x10400);utf8::upgrade($x);my$y=lc$x;while(length$y){print ord($y),":";substr($y,0,1)="";}'],
 ['utf8-flag','my$x="abc";utf8::upgrade($x);my$y=lc$x;print utf8::is_utf8($y),":",$y;'],
 ['bytes','my$x=chr(0x10428)."a";BEGIN{$^H|=8}my$y=lc$x;print utf8::is_utf8($y)?1:0,":",unpack("H*",$y);'],
 ['nul','print unpack("H*",lc("a".chr(0)."b"));'],
 ['page','my$x=("a"x4095)."z";my$y=lc$x;print length($y),":",substr($y,4093),":",substr($x,4093);'],
 ['undef','BEGIN{${^WARNING_BITS}="U"x21}my$x;print lc($x);'],
 ['warning-hook','$SIG{__WARN__}=sub{print $_[0]};BEGIN{${^WARNING_BITS}="U"x21}my$x;print lc($x);'],
 ['greek-context','my$y=lc(chr(927).chr(931));print ord($y),":",ord(substr($y,1));'],
 ['directive-order','my%h=(TODO=>1,skip=>1);print join ":",sort{lc $b cmp lc $a}keys%h;'],
 ['core','print CORE::lc("abc");'],
])test('M59 lowercase '+name,async()=>{
 const p=reference('m59-lc-'+name,code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000}),r=run(a);
 assert.equal(r.exitCode===0,p.status===0,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
