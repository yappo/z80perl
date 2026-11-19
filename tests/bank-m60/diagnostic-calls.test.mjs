import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession, imageText, metadata, source, run, s} from '../bank-b6/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m41/reference.mjs';

const cases = [
  ['conditional-die', 'print 0 ? die("bad") : "ok";'],
  ['catch-list', 'eval {1 ? die("a","b\\n") : 3}; print $@;'],
  ['empty-die', 'eval {die()}; print $@;'],
  ['keyword-line', 'eval {die(\n "here"\n)}; print $@;'],
  ['warn-value', 'print warn("w\\n") + 2;'],
  ['nested', 'eval { die(warn("w\\n"), "x\\n") }; print $@;'],
  ['empty-warn', 'warn();print "end";'],
  ['bare-operators', 'warn "a","b\\n";eval { die "x\\n" };print $@;'],
  ['core-qualified', 'eval {CORE::die ("full\\n")}; print $@;'],
];
for(const [name,code] of cases)test('diagnostic call '+name,async()=>{
  const p=reference('m60-diagnostic-'+name,code);
  const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:150000000});
  const r=run(a);
  assert.equal(r.stdout,p.stdout);
  assert.equal(r.stderr,p.stderr);
  assert.equal(r.exitCode,p.status);
  assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
