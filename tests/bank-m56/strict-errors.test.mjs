import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m41/reference.mjs';
const strict='BEGIN {$^H |= 0x400;}';
const cases=[
 ['two-scalars',strict+'print $undeclared_a,$undeclared_b;'],
 ['repeated',strict+'print $a_bad,$a_bad;'],
 ['multiple-lines',strict+'\nprint $first;\nprint $second;'],
 ['sigils',strict+'print $s;print @ar;print %ha;'],
 ['eval','eval q{'+strict+'print $first,$second;};print $@;print "alive";'],
 ['mixed-arity',strict+'sub f($){$_[0]} print $missing; f(); print $other;'],
 ['declared',strict+'my $s=1;our $g=2;print $s,$g,$main::g;'],
];
for(const[name,code]of cases)test('M56 strict diagnostic list '+name,async()=>{
 const p=reference('m56-strict-'+name,code);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000});const r=run(a);
 assert.equal(r.exitCode===0,p.status===0,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
