import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m40/reference.mjs';
function at(m,label){const c=m.cpu.getState();return !c.queueDepth&&c.registers.pc===s[label]&&m.memory.locate(s[label]).page===image.kernel.symbolPages[label]+((s[label]>>>12)-2);}
for(const [name,code,label]of [
 ['write','BEGIN {$^H{x}=7;}print 1;','HINTS40_MUTATING'],
 ['snapshot','BEGIN {$^H{x}=7;$^H{y}=8;}print 1;','HINTS40_CLONE_NEXT'],
 ['scope','BEGIN {$^H{x}=7;}{BEGIN {$^H{x}=8;}}print 1;','HINTS40_SCOPE_LEAVE'],
 ['eval','BEGIN {$^H{x}=7;}print eval q{BEGIN {print $^H{x};}1};','HINTS40_EVAL_SEED'],
 ['caller','BEGIN {$^H{x}=7;}sub f {my @c=caller(0);print $c[10]->{x};}f();','HINTS40_HASH_CLONE'],
 ['version','use v5.44;print 1;','HINTS40_VERSION_ACCEPTED'],
])test('M40 save/restore '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:180_000_000});a.start();
 a.machine.advance(180_000_000,m=>at(m,label));assert.equal(a.machine.done,false,label);a.pause();
 const b=await ExecutionSession.restore(metadata,imageText,await a.save());const r=run(a),q=run(b),ref=reference('state-'+name,code);
 assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.equal(q.tstates,r.tstates);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
for(const [name,code,label,space]of [
 ['scalar','BEGIN {$^H=7;}','HINTS40_NEW','V32_NAMESPACE'],
 ['hash','BEGIN {$^H{x}=7;}','HINTS40_HASH_NEW','V32_NAMESPACE'],
 ['snapshot','BEGIN {$^H{x}=7;}print 1;','HINTS40_HASH_CLONE','V32_NAMESPACE'],
 ['scope','BEGIN {$^H{x}=7;}{print 1;}','HINTS40_SCOPE_CLONE','V32_NAMESPACE'],
 ['eval','BEGIN {$^H{x}=7;}print eval q{1};','HINTS40_EVAL_SEED','V32_NAMESPACE'],
])test('M40 allocation failure '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:180_000_000});a.start();
 a.machine.advance(180_000_000,m=>at(m,label));assert.equal(a.machine.done,false,label);
 for(let i=0;i<4;i++)a.memory.write(s[space]+4+i,0);
 a.machine.run();assert.equal(a.machine.exitCode,7,JSON.stringify(a.machine.result()));assert.equal(a.machine.fault,null);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
