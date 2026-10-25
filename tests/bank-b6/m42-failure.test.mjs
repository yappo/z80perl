import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,s,image} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
function at(m,label){const c=m.cpu.getState();return !c.queueDepth&&c.registers.pc===s[label]&&m.memory.locate(s[label]).page===image.kernel.symbolPages[label]+((s[label]>>>12)-2);}
for(const [name,code,label,space]of [
 ['quote-frame','my @a=(7);print "$a[0]";','QUOTE42_BEGIN','VC_NAMESPACE'],
 ['quote-storage','my @a=(7);print "$a[0]";','QUOTE42_PUSH','BF_NAMESPACE'],
])test('M42 allocation failure '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:220_000_000});a.start();
 a.machine.advance(220_000_000,m=>at(m,label));assert.equal(a.machine.done,false,label);assert.ok(at(a.machine,label),"Did not reach "+label);assert.ok(Number.isInteger(s[space]),space);
 for(let i=0;i<4;i++)a.memory.write(s[space]+4+i,0);
 a.machine.run();assert.equal(a.machine.exitCode,7,JSON.stringify(a.machine.result()));assert.equal(a.machine.fault,null);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
