import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m41/reference.mjs';
const enable='BEGIN {${^WARNING_BITS}=pack("H*","000000004000000040");}';
const fatal='BEGIN {${^WARNING_BITS}=pack("H*","00000000c0000000c0");}';
const cases={
 normal:enable+'sub f {my $x=1;$x;}*f=sub {my $x=2;$x;};print f();',
 constant:'sub f () {1}*f=sub () {2};print f();',
 suppressed:'BEGIN {${^WARNING_BITS}="";}sub f () {1}*f=sub () {2};print f();',
 fatal:fatal+'sub f {my $x=1;$x;}eval {*f=sub {my $x=2;$x;}};print $@,f();',
 hook:enable+'sub f {my $x=1;$x;}$SIG{__WARN__}=sub {print "hook:",$_[0]};*f=sub {my $x=2;$x;};print f();',
 prototype:'sub f () {1}*f=sub {my $x=2;$x;};print f();',
};
for(const [name,code]of Object.entries(cases))test('M41 glob warnings '+name,async()=>{
 const ref=reference('glob-'+name,code);
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:220_000_000});const r=run(x);
 assert.equal(r.status,ref.status?'abnormal':'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
