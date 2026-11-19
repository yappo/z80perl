import test from 'node:test';import assert from 'node:assert/strict';
import{ExecutionSession,imageText,metadata,source,run,s}from'../bank-b6/fixture.mjs';
import{reference}from'../../tools/m41/reference.mjs';import{checkBankOwnership}from'../../tools/shared/bank-inspect.mjs';
for(const[name,code]of[
 ['reverse-default','BEGIN{${^WARNING_BITS}="U"x21}my$x=reverse();print$x;'],
 ['reverse-fatal','BEGIN{${^WARNING_BITS}=chr(0)x20 . chr(48)}eval{my$x;my$y=reverse("a",$x)};print $@;'],
 ['uppercase-hook-die','BEGIN{${^WARNING_BITS}="U"x21}$SIG{__WARN__}=sub{die "hook\n"};eval{my$x;my$y=uc$x};print$@;'],
])test('M59 string warning '+name,async()=>{
 const p=reference('m59-string-warning-'+name,code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:160000000}),r=run(a);
 assert.equal(r.exitCode===0,p.status===0,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
