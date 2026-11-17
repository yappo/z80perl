import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m41/reference.mjs';
const cases=[
 ['if','for(1..40){my $s=$_ . "";print $s if $_==40;}'],
 ['unless','my $s="yes";print $s unless 0;print $s unless 1;'],
 ['while','my $s="x";my $n=0;print $s while ++$n<3;'],
 ['until','my $s="x";my $n=0;print $s until ++$n==3;'],
 ['for','my $s="x";print $s for 1..3;'],
 ['foreach','my $s="x";print $s foreach 1..3;'],
 ['word-operator','my $s="a";print $s eq "a";print $s x 2;'],
 ['handle-term','my $f=\\*STDOUT;print $f "x";print $f chr(65);'],
 ['longer-word','sub iffy {"yes"}sub unless_x {"ok"}my $f=\\*STDOUT;print $f iffy();print $f unless_x();'],
];
for(const[name,code]of cases)test('M56 print destination versus '+name,async()=>{
 const p=reference('m56-print-'+name,code);assert.equal(p.status,0,p.stderr);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000});const r=run(a);
 assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
