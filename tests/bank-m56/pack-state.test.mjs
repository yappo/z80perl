import test from 'node:test';import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from '../bank-b6/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m41/reference.mjs';
function at(m,label){const c=m.cpu.getState(),ad=s[label];return !c.queueDepth&&c.registers.pc===ad&&m.memory.locate(ad).page===image.kernel.symbolPages[label]+(ad>=8192?(ad>>>12)-2:0);}
for(const label of ['PACK56_SUSPEND','PACK56_RESTORE'])test('M56 pack saves and restores '+label,async()=>{
 const code='BEGIN{${^WARNING_BITS}="U" x 21;}my $x=300;$SIG{__WARN__}=sub{print "W:",$_[0]};print unpack("H*",pack("a* C2","prefix",$x,301));';
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000});
 a.machine.advanceObserved(120000000,m=>at(m,label));assert(at(a.machine,label),label);a.pause();
 const b=await ExecutionSession.restore(metadata,imageText,await a.save()),r=run(a),q=run(b),p=reference('m56-pack-state-'+label,code);
 assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.equal(q.tstates,r.tstates);assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);
 assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
