import test from 'node:test';import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
for(const[name,code]of [
 ['undefined','sub f;print defined(&f)?1:0;'],
 ['later','sub f;sub f {7} print f;'],
 ['prototype','sub f($);sub f($) {$_[0]+2} print f 3;'],
 ['block','sub f(&);sub f(&){$_[0]->()} print f {7};'],
 ['existing','sub f {8} sub f;print f;'],
 ['autoload','sub f;sub AUTOLOAD {print $AUTOLOAD}f();'],
 ['error','sub f;f();'],
 ['prototype-error','sub f($); f(1,2);'],
])test('M59 declaration '+name,async()=>{let p=reference('m59-forward-'+name,code);let a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:150000000});let r=run(a);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);assert.equal(r.exitCode===0,p.status===0);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);});
