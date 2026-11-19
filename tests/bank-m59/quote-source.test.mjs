import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
// A repeated character must not consume one bank-call frame per iteration.
for(const [name,character] of [['unicode','Ā'],['hex-escape','\\x41']]) {
 test('M59 long quoted source '+name,async()=>{
  const depths=[];
  for(const length of [1,200,4200]){
   const code='BEGIN{$^H|=8388608;}my$x="'+character.repeat(length)+'";print length$x;';
   const p=reference('m59-quote-source-'+name+'-'+length,code);
   const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:400000000});
   const r=run(a);
   assert.equal(r.exitCode,p.status,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
   assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
   depths.push(65534-a.machine.minSp);
  }
  assert.ok(Math.max(...depths)-Math.min(...depths)<64,JSON.stringify(depths));
 });
}
for(const [name,code] of [
 ['double-controls','my$x="\0\x01\x08\x0b\x0c\x1f\x7f";print unpack("H*",$x);'],
 ['single-controls',"my$x='\0\x01\x08\x0b\x0c\x1f\x7f';print unpack('H*',$x);"],
 ['arrow-text',String.raw`my$a="A";my$r=[7];print "$a->x|$a-> [0]|$a->()|$r->[0]";`],
 ['comment-controls','# \0\x01\x08\x0b\x0c\x1f\x7f\nprint "ok";'],
])test('M59 context-sensitive source bytes '+name,async()=>{
 const p=reference('m59-source-context-'+name,code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:100000000}),r=run(a);
 assert.equal(r.exitCode,p.status,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
