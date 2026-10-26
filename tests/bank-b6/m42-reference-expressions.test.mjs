import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m42/reference.mjs';
const cases=[
 ['eval-constant','my $r=\\eval "7";print ref($r),":",$$r;'],
 ['eval-variable','my $x=7;my $r=\\eval q{$x};$$r=8;print $x,":",$$r;'],
 ['eval-block','my $x=7;my $r=\\eval {$x};$$r=8;print $x,":",$$r;'],
 ['do-block','my $r=\\do {7};print ref($r),":",$$r;'],
 ['do-variable','my $x=7;my $r=\\do {$x};$$r=8;print $x,":",$$r;'],
 ['selected-variable','my $x=7;my $y=9;my $r=\\(1?$x:$y);$$r=8;print $x,":",$y,":",$$r;'],
 ['undef','my $r=\\undef;print ref($r),":",defined($$r)?1:0;'],
 ['builtin','my $r=\\length "abc";print ref($r),":",$$r;'],
 ['nested','my $r=\\\\7;print ref($r),":",ref($$r),":",$$$r;'],
 ['failed-eval','my $r=\\eval {die "X\\n"};print ref($r),":",defined($$r)?1:0,":",$@;'],
];
for(const [name,code]of cases)test('M42 reference expression '+name,async()=>{
 const ref=reference('refexpr-'+name,code);assert.equal(ref.status,0,ref.stderr);
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:180_000_000});const r=run(x);
 assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
