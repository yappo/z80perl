import test from 'node:test';import assert from 'node:assert/strict';
import{ExecutionSession,imageText,metadata,source,run,s}from'../bank-b6/fixture.mjs';
import{reference}from'../../tools/m41/reference.mjs';import{checkBankOwnership}from'../../tools/shared/bank-inspect.mjs';
for(const[name,code]of[
 ['ascii','print ucfirst("hello WORLD");'],
 ['default','$_="hello";print ucfirst(),":",ucfirst;'],
 ['empty','print "[",ucfirst(""),"]";'],
 ['byte','print unpack("H*",ucfirst(chr(0xe9)."abc"));'],
 ['unicode','for my$n(0x1c6,0xdf,0xfb03,0x10428){my$x=chr($n)."abc";utf8::upgrade($x);my$r=ucfirst$x;while(length$r){print ord($r),":";substr($r,0,1)="";}print ";";}'],
 ['bytes','BEGIN{$^H|=8}print unpack("H*",ucfirst(chr(0x100)."abc"));'],
 ['undef','BEGIN{${^WARNING_BITS}="U"x21}my$x;print ucfirst$x;'],
 ['core','print CORE::ucfirst("hello");'],
])test('M59 ucfirst '+name,async()=>{
 const p=reference('m59-ucfirst-'+name,code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000}),r=run(a);
 assert.equal(r.exitCode,p.status,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
