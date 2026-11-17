import test from 'node:test';
import assert from 'node:assert/strict';
import {spawnSync} from 'node:child_process';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';

const code='my @a=(1,2,3);my %h=(sum=>0);for(@a){$h{sum}+=$_}eval{die "caught\\n"};print $h{sum},":",$@;';
test('current runtime parses collections and exceptions, steps, pauses and restores exactly',async()=>{
 const reference=spawnSync('build/m0/reference/perl-5.44.0/perl',['-e',code]);assert.equal(reference.status,0,String(reference.stderr));
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:100000000});
 run(a,'compile');assert.equal(a.machine.done,false);
 run(a,'op');assert.equal(a.machine.done,false);
 run(a,'boundary');const saved=await a.save();
 const b=await ExecutionSession.restore(metadata,imageText,saved);
 const r=run(a),q=run(b);
 assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,String(reference.stdout));assert.equal(r.stderr,String(reference.stderr));
 assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);assert.equal(q.tstates,r.tstates);
 assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
