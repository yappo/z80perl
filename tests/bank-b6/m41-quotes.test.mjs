import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m41/reference.mjs';
const cases=[
 ['paired', 'print q(a(b)c),q[a[b]c],q<a<b>c>,q{a{b}c};'],
 ['escaped', String.raw`print q(a\(b\)c),q[a\[b\]c],q<a\<b\>c>,q{a\{b\}c};`],
 ['qq', String.raw`my $v=7;print qq(a($v)b),qq[a[$v]b],qq<a<$v>b>,qq{a{$v}b};`],
 ['qq-escaped', String.raw`my $v=7;print qq(a\($v\)b),qq[a\[$v\]b],qq<a\<$v\>b>,qq{a\{$v\}b};`],
 ['unpaired', String.raw`my $v=7;print q/a\/b/,qq!a\!$v!,q|a\|b|;`],
 ['bulk', 'print q(abcdefghijklmnopqrst(uvwxyz)0123456789),q[abcdefghijklmnopqrst[uvwxyz]0123456789],q<abcdefghijklmnopqrst<uvwxyz>0123456789>;'],
 ['eval-empty-prototype','my $f=eval(q(sub () {7}));print $@;print $f->();'],
 ['backslash', String.raw`print q\abc\,qq\def\;`],
 ['location', 'my $v=qq(first\nsecond);\nprint __LINE__,":",$v;'],
];
for(const [name,code]of cases)test('M41 quote delimiters '+name,async()=>{
 const ref=reference(name,code);assert.equal(ref.status,0,ref.stderr);
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200_000_000});const r=run(x);
 assert.equal(r.status,'normal',JSON.stringify({err:r.stderr,exit:r.exitCode,t:r.tstates}));assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
