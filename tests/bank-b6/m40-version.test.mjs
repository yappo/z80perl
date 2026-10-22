import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m40/reference.mjs';
const cases=[
 ['defaults','use v5.10;BEGIN {print $^H;}'],
 ['strict','use v5.12; $x=1;'],
 ['modern','use v5.44;BEGIN {print $^H;}'],
 ['explicit','BEGIN {$^H|=128;$^H&=~1024;}use v5.12;$x=3;print $x;'],
 ['scope','use v5.12;{BEGIN {$^H|=128;$^H&=~1024;}$x=3;}my $y=4;print $main::x+$y;'],
 ['same','use v5.44;use v5.44;print 1;'],
 ['conflict-new','use v5.12;use v5.44;'],
 ['conflict-old','use v5.44;use v5.12;'],
 ['downgrade','use v5.12;use v5.10;'],
 ['no','no v6;BEGIN {print $^H;} $x=7;print $x;'],
 ['require','require v5.12; $x=7;print $x;'],
 ['eval','use v5.44;eval q{use v5.12;};print $@;'],
];
for(const [name,code]of cases)test('M40 version '+name,async()=>{
 const ref=reference('version-'+name,code);
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:150_000_000});const r=run(x);
 assert.equal(r.status,ref.status?'abnormal':'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
