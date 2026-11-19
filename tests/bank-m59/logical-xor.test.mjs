import test from 'node:test';import assert from 'node:assert/strict';
import{ExecutionSession,imageText,metadata,source,run,s}from'../bank-b6/fixture.mjs';
import{reference}from'../../tools/m41/reference.mjs';import{checkBankOwnership}from'../../tools/shared/bank-inspect.mjs';
for(const[name,code]of[
 ['table','for my$a(0,1){for my$b(0,1){print "[",($a xor $b),"]";}}'],
 ['truth','for my$a(undef,"","0","00",[],{}){print(($a xor 0)?1:0);}'],
 ['both','my$n=0;sub f{print ++$n;return $_[0]}print ":",(f(1) xor f(1)),":",$n;'],
 ['precedence','print((1 xor 0 or 1)?1:0);print((0 or 1 xor 1)?1:0);print((1 xor 1 and 0)?1:0);'],
 ['or','my$n=0;print (1 or ++$n),":",$n;'],
 ['assignment','my$a=0;my$b=1;my$x=$a xor $b;print $x,":",($a xor $b);'],
 ['warnings','BEGIN{${^WARNING_BITS}="U"x21}my$x;print ($x xor undef);'],
 ['exception','sub f{die "caught\\n"}eval{my$x=1 xor f()};print $@;'],
])test('M59 logical xor '+name,async()=>{
 const p=reference('m59-xor-'+name,code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:160000000}),r=run(a);
 assert.equal(r.exitCode,p.status,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
for(const code of ['sub f{wait}print "ok";','sub f{CORE::wait()}print "ok";','sub f{wait()}print "ok";'])test('M59 wait parses unexecuted '+code,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source('BEGIN{$^H|=512;}'+code)],{maxTstates:120000000}),r=run(a);assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,'ok');
});
test('M59 wait rejects actual process control',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source('wait;print "bad";')],{maxTstates:120000000}),r=run(a);assert.equal(r.exitCode,32);assert.equal(r.stdout,'');
});
