import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from '../bank-b6/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m41/reference.mjs';
function at(m,label){const c=m.cpu.getState(),ad=s[label];return !c.queueDepth&&c.registers.pc===ad&&m.memory.locate(ad).page===image.kernel.symbolPages[label]+(ad>=8192?(ad>>>12)-2:0);}
for(const label of ['PROTOTYPE56_STORE_READY','PROTOTYPE56_CACHED'])test('M56 prototype ownership save '+label,async()=>{
 const code='BEGIN{${^WARNING_BITS}="\\xff"x21;}eval q{sub f($$){1}sub f($){2}};print $@;',p=reference('m56-proto-state-'+label,code);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:250000000});
 a.machine.advanceObserved(180000000,m=>at(m,label));assert(at(a.machine,label),label);a.pause();
 const b=await ExecutionSession.restore(metadata,imageText,await a.save()),r=run(a),q=run(b);
 assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.equal(q.tstates,r.tstates);assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);
 assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
