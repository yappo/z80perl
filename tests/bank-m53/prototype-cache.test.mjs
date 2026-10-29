import path from 'node:path';
import {spawnSync} from 'node:child_process';
import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const lib=path.resolve('build/m0/reference/perl-5.44.0/lib');
const cases=[
 ['unknown-after-empty','sub zero () {0} if(0){Missing::call("a")} print "ok";'],
 ['unknown-after-scalar','sub one ($) {$_[0]} if(0){Missing::call(1,2)} print one(4);'],
 ['unknown-after-slurpy','sub many (@) {scalar @_} if(0){Missing::call(1,2)} print many(4,5);'],
 ['forward-after-empty','sub zero () {0} print later(1,2);sub later {scalar @_}'],
 ['still-check-known','sub one ($) {$_[0]} if(0){Missing::call(1,2)} print one(4,5);'],
];
for (const [name,code] of cases) test('M53 prototype cache '+name,async()=>{
  const p=spawnSync(path.dirname(lib)+'/perl',['-I'+lib,'-e','#line 1 "case.pl"\n'+code]);
  assert.equal(p.error,undefined);
  assert.equal(p.signal,null);
  const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:300000000});
  const r=run(a);
  if(p.status===0){
    assert.equal(r.exitCode,0,r.stderr);
    assert.deepEqual(Buffer.from(a.machine.stdout),p.stdout);
    assert.deepEqual(Buffer.from(a.machine.stderr),p.stderr);
  }else{
    assert.equal(r.exitCode,58,r.stderr);
    assert.match(r.stderr,/Too many arguments for main::one/);
  }
  assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
