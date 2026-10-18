import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m37/reference.mjs';
const inputs=[
 ['comma','split /,/, "a,b,c"'],
 ['limit-one','split /,/, "a,b,c",1'],
 ['limit-two','split /,/, "a,b,c",2'],
 ['trailing-zero','split /,/, "a,b,,,"'],
 ['trailing-negative','split /,/, "a,b,,,",-1'],
 ['empty','split /,/, "",-1'],
 ['empty-positive','split /,/, "",1'],
 ['all-empty','split /,/, ",,,"'],
 ['space','split " ", " a  b\\tc\\n"'],
 ['space-negative','split " ", " a  b  ",-1'],
 ['space-one','split " ", " a  b  ",1'],
 ['space-only','split " ", "  ",-1'],
 ['literal-space','split / /, " a  b "'],
 ['empty-pattern','split //, "abc"'],
 ['empty-pattern-negative','split //, "abc",-1'],
 ['empty-greedy','split /b*/, "abc"'],
 ['empty-lazy','split /.*?/, "abc",-1'],
 ['captures','split /(-|,)/, "a-b,c",2'],
 ['missing-captures','split /(-)|(,)/, "a-b,c"'],
 ['capture-trailing','split /(,)/, "a,,"'],
 ['line-start','split /^/, "a\\nb\\nc"'],
 ['dynamic','split $p, "abc"'],
 ['default-subject','split /,/'],
 ['default','split'],
 ['parenthesized','split(/,/,"a,b",2)'],
 ['parenthesized-empty','split()'],
];
for(const [name,expr] of inputs)test('M37 split '+name,async()=>{
 const code=`$_="a,b c";my $p="b";my @a=(${expr});print scalar(@a),":";for my $x(@a){print defined($x)?"<".$x.">":"U"} print ":",scalar(${expr});`;
 const ref=reference('split-'+name,code);assert.equal(ref.status,0,ref.stderr);
 const session=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200_000_000});const r=run(session);
 assert.equal(r.status,'normal',JSON.stringify({stderr:r.stderr,phase:r.phase,exit:r.exitCode}));assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(session.memory,s,{machineRoots:true}).problems,[]);
});
