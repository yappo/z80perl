import test from 'node:test';import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from '../bank-b6/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';import {formatMedia} from '../../tools/m45/media.mjs';
function at(m,label){const c=m.cpu.getState(),ad=s[label];return !c.queueDepth&&c.registers.pc===ad&&m.memory.locate(ad).page===image.kernel.symbolPages[label]+(ad>=8192?(ad>>>12)-2:0);}
for(const[label,code]of [
 ['UNICODE56_LENGTH_SUSPEND','$SIG{__WARN__}=sub{print "W:",$_[0]};open my$f,"<:utf8","bad";my$s=<$f>;print length($s),length($s);'],
 ['UNICODE56_LENGTH_RESUME','$SIG{__WARN__}=sub{print "W:",$_[0]};open my$f,"<:utf8","bad";my$s=<$f>;print length($s),length($s);'],
 ['IO52_WARNING_SUSPENDED','$SIG{__WARN__}=sub{print "W:",$_[0]};open my$f,">:encoding(UTF-8)","out";print $f chr(0x110000).chr(0xd800);close$f;'],
 ['UNICODE56_PRINT_RESUME','$SIG{__WARN__}=sub{print "W:",$_[0]};open my$f,">:encoding(UTF-8)","out";print $f chr(0x110000).chr(0xd800);close$f;'],
])test('M56 Unicode warning save '+label,async()=>{const a=await ExecutionSession.create(metadata,imageText,[source(code)],{storageBytes:formatMedia([{name:'bad',bytes:Buffer.from([97,255])}],{bytes:32768}),maxTstates:200000000});a.machine.advanceObserved(120000000,m=>at(m,label));assert(at(a.machine,label),label);a.pause();const b=await ExecutionSession.restore(metadata,imageText,await a.save()),r=run(a),q=run(b);assert.equal(r.exitCode,0,r.stderr);assert.equal(q.tstates,r.tstates);assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());assert.deepEqual(b.machine.storage.bytes,a.machine.storage.bytes);assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);});
