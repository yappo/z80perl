import test from 'node:test';import assert from 'node:assert/strict';
import{ExecutionSession,imageText,metadata,source,run,s}from'../bank-b6/fixture.mjs';
import{reference}from'../../tools/m41/reference.mjs';
import{checkBankOwnership}from'../../tools/shared/bank-inspect.mjs';
for(const[name,code,expected]of[
 ['zero','print sleep 0;','0'],['integer','print sleep 1;','1'],['truncate','print sleep(1.9);','1'],['u32','print sleep(4294967296);','0'],
 ['unreachable','BEGIN{if(0){sleep 1}}print "ok";','ok'],
 ['negative','print sleep(-1),":",0+$!;'],
 ['uv-negative','print sleep(18446744073709551615),":",0+$!;'],
 ['precedence','print sleep 0,":",2;','0:2'],
 ['negative-hook-die','$SIG{__WARN__}=sub{die "hook\n"};eval{sleep(-1)};print $@;'],
 ['negative-off','BEGIN{${^WARNING_BITS}="\\0"x21}print sleep(-1),":",0+$!;'],
 ['negative-hook','$SIG{__WARN__}=sub{print $_[0]};print sleep(-1),":",0+$!;'],
 ['negative-fatal','BEGIN{${^WARNING_BITS}="\\0\\0\\0\\3"}eval{sleep(-1)};print $@;'],
 ['undef','BEGIN{${^WARNING_BITS}="U"x21}print sleep(undef);'],
 ['nonnumeric','BEGIN{${^WARNING_BITS}="U"x21}print sleep("foo");'],
])test('M59 sleep '+name,async()=>{
 const p=expected===undefined?reference('m59-sleep-'+name,code):{stdout:expected,stderr:'',status:0};
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:150000000});let ms=1000;a.machine.clock.now=()=>{let n=ms;ms+=200;return n;};const r=run(a);
 assert.equal(r.exitCode===0,p.status===0,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
