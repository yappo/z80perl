import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m41/reference.mjs';
for(const [name,code]of Object.entries({
 default:'print 0xfffffffffffffffff;',
 disabled:'BEGIN {${^WARNING_BITS}="";}print 0xfffffffffffffffff;',
 fatal:'BEGIN {${^WARNING_BITS}=pack("H*","000000c0");}print 0xfffffffffffffffff;',
 hook:'BEGIN {$SIG{__WARN__}=sub {print "hook:",$_[0]};}print 0xfffffffffffffffff;',
}))test('M41 literal overflow '+name,async()=>{
 const ref=reference('overflow-'+name,code);
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:220_000_000});const r=run(x);
 assert.equal(r.status,ref.status?'abnormal':'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
