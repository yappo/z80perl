import test from 'node:test';import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const cases=[
 ['declaration','sub f(&$){$_[0]->($_[1])} print "declared";'],
 ['explicit-sub','sub f(&$){$_[0]->($_[1])} print f(sub { $_[0]+2 },3);'],
 ['block','sub f(&@){my$c=shift;$c->(@_)} print f { $_[0]+2 } 3,4;'],
 ['block-closure','my$n=3;sub f(&){$_[0]->()} print f { ++$n },":",$n;'],
 ['optional','sub f(&;@){my$c=shift;$c->(@_)} print f { scalar @_ };'],
 ['code-ref','sub g {7} sub f(&){$_[0]->()} print f(\\&g);'],
 ['undef','sub f(&){print defined($_[0])?1:0} f(undef);'],
 ['amp-bypass','sub f(&){print $_[0]} &f(7);'],
 ['bad-constant','sub f(&){} f(3);'],
 ['bad-variable','sub f(&){} my$x=sub{};f($x);'],
];
for(const[name,code]of cases)test('M59 prototype '+name,async()=>{
 const ref=reference("m59-"+name,code);const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:250000000});const r=run(a);
 assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);assert.equal(r.exitCode===0,ref.status===0);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
