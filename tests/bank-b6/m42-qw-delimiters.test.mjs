import test from 'node:test';import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m42/reference.mjs';
const cases=[
 ['slash','for my $var(qw/ CARP_NOT ISA /){print $var;}'],
 ['punctuation','print join(":",qw|a b|),";",join(":",qw!c d!);'],
 ['paired','print join(":",qw[a [b] c]),";",join(":",qw<d <e> f>);'],
 ['escaped','print join(":",qw/a\\/b c\\d/);'],
 ['empty','my @a=qw//;print scalar(@a);'],
 ['nested-words','my @a=qw[a [b c] d];print join(":",@a);'],
];
for(const [name,code]of cases)test('M42 qw delimiters '+name,async()=>{
 const ref=reference('qw-'+name,code);assert.equal(ref.status,0,ref.stderr);
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:180_000_000});const r=run(x);
 assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
