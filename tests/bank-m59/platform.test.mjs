import test from 'node:test';import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
test('M59 virtual platform globals under strict',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source('BEGIN {$^H|=1024}print $0,":",$^X,":",$^O,":",$$;', 'program.pl')],{maxTstates:100000000});
 const r=run(a);assert.equal(r.stdout,'program.pl:z80perl:z80perl:1',r.stderr);assert.equal(r.stderr,'');assert.equal(r.exitCode,0);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});

test('M59 bare dotted version has the same components as v-prefixed literal',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source('print $^V eq 5.44.0,":",5.44.0 eq v5.44.0;')],{maxTstates:100000000});const r=run(a);assert.equal(r.stdout,'1:1',r.stderr);assert.equal(r.stderr,'');assert.equal(r.exitCode,0);
});
