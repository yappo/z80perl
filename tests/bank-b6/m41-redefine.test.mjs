import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m41/reference.mjs';
const cases={
 equal:'BEGIN {${^WARNING_BITS}=pack("H*","0000000040");}sub f () {1}sub f () {1}print f();',
 normal:'BEGIN {${^WARNING_BITS}=pack("H*","0000000040");}sub f {my $x=1;$x;}sub f {my $x=2;$x;}print f();',
 fatal:'BEGIN {${^WARNING_BITS}=pack("H*","00000000c0");}sub f () {1}sub f () {2}print f();',
 suppressed:'BEGIN {${^WARNING_BITS}="";}sub f () {1}sub f () {2}print f();',
 hook:'BEGIN {$SIG{__WARN__}=sub {print "hook:",$_[0]};}sub f () {1}sub f () {2}print f();',
 prototype:'sub f () {1}sub f {my $x=2;$x;}print f();',
 'prototype-disabled':'BEGIN {${^WARNING_BITS}="";}sub f () {1}sub f {my $x=2;$x;}print f();',
 'eval-fatal':'BEGIN {${^WARNING_BITS}=pack("H*","00000000c0");}eval q{sub f () {1}sub f () {2}};print $@;',
};
for(const [name,code]of Object.entries(cases))test('M41 redefinition '+name,async()=>{
 const ref=reference('redefine-'+name,code);
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:220_000_000});const r=run(x);
 assert.equal(r.status,ref.status?'abnormal':'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
