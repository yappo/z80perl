import test from 'node:test';import assert from 'node:assert/strict';
import{ExecutionSession,imageText,metadata,source,run,s,image}from'../bank-b6/fixture.mjs';
import{fixture,add,pause,owners,release}from'../bank-b5/fixture.mjs';
import{checkBankOwnership}from'../../tools/shared/bank-inspect.mjs';
const code='my$x="a".chr(223).chr(0x10428);utf8::upgrade($x);my$u=uc$x;my$r=reverse$u;my@a=(1,2,3,4);my@b=reverse@a;print length($u),":",ord($r),":",@b;';
test('M59 uppercase and reverse full release',()=>{
 const f=fixture([code],add+'\nlive: NOP',{pages:256,maxTstates:180000000});pause(f);owners(f);release(f);
});
for(const[name,label,code,extra]of[
 ['uppercase-buffer','UPPER59_WRITE_BYTE','my$x="a".chr(223).chr(0x10428);utf8::upgrade($x);my$y=uc$x;print length$y;',()=>true],
 ['reverse-list','REVERSE59_PAIR','my@x=(1,2,3,4);my@y=reverse@x;print@y;',m=>m.memory.read(s.RV59_LEFT)!==0],
 ['reverse-string','REVERSE59_BYTE','my$x="a".chr(0x10428)."bc";my$y=reverse$x;print ord($y),":",length($y);',()=>true],
])test('M59 saved '+name+' resumes Z80 work',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:180000000}),address=s[label],page=image.kernel.symbolPages[label]+(address>>>12)-2;
 const at=m=>{const c=m.cpu.getState();return !c.queueDepth&&c.registers.pc===address&&m.memory.locate(address).page===page&&extra(m);};
 a.machine.advanceObserved(180000000,at);assert(at(a.machine));a.pause();
 const b=await ExecutionSession.restore(metadata,imageText,await a.save()),r=run(a),q=run(b);
 assert.equal(r.exitCode,0,r.stderr);assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);assert.equal(q.tstates,r.tstates);assert.deepEqual(a.memory.snapshot(),b.memory.snapshot());assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
