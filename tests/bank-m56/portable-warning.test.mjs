import test from 'node:test';import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m41/reference.mjs';
const warn='BEGIN {${^WARNING_BITS}="U" x 21;}';
for(const[name,code]of [
 ['hex',warn+'print 0x100000000;'],['octal',warn+'print 040000000000;'],
 ['explicit-octal',warn+'print 0o40000000000;'],['binary',warn+'print 0b100000000000000000000000000000000;'],
 ['boundary',warn+'print 0xffffffff;'],['decimal',warn+'print 4294967296;'],
 ['overflow',warn+'print 0x10000000000000000;'],
 ['hook',warn+'BEGIN{$SIG{__WARN__}=sub{print "W:",$_[0]}}print 0x100000000;'],
 ['off','print 0x100000000;'],
 ['fatal','BEGIN{${^WARNING_BITS}="\\xff" x 21;}print 0x100000000;'],
])test('M56 portability warning '+name,async()=>{
 const p=reference('m56-portable-'+name,code);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000});const r=run(a);
 assert.equal(r.exitCode===0,p.status===0,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
