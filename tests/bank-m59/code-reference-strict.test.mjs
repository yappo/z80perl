import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const cases=[
 ['goto-reference','sub g{print "ok"}sub f{my$n="g";goto \\&$n}f();'],
 ['goto-amp','sub g{print "ok"}sub f{my$n="g";goto &$n}f();'],
 ['reference','sub g{7}my$n="g";my$r=\\&$n;print $r->();'],
 ['defined','sub g{7}my$n="g";print defined &$n ? 1 : 0;'],
 ['undef','sub g{7}my$n="g";undef &$n;print defined &g ? 1 : 0;'],
 ['call','sub g{print "bad"}my$n="g";&$n;'],
 ['explicit-call','sub g{print "bad"}my$n="g";&$n();'],
 ['defined-explicit-call','sub g{print "bad"}my$n="g";print defined(&$n());'],
];
for(const[name,body]of cases)test('M59 strict CODE reference '+name,async()=>{
 const code='BEGIN{$^H|=2;}'+body,p=reference('m59-code-strict-'+name,code);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:100000000});const r=run(a);
 assert.equal(r.stdout,p.stdout,r.stderr);assert.equal(r.stderr,p.stderr);assert.equal(r.exitCode===0,p.status===0);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
