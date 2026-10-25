import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m41/reference.mjs';
const enable='BEGIN {${^WARNING_BITS}=pack("H*","0000000400000000000004");}';
const cases=[
 ['scope',enable+'my $x;{BEGIN {${^WARNING_BITS}="";}print $x+1;}print $x+2;',{}],
 ['eval-nested',enable+'print eval q{eval q{my $x; $x+1;}};',{}],
 ['generated-cv','my $f;{'+enable+'$f=eval q{sub {my $x; $x+1;}};}print $f->();',{}],
 ['require-reset',enable+'require A;print A::f();',{'lib/A.pm':'package A;sub f {my $x; $x+1;}1;'}],
 ['require-own-mask','require A;print A::f();',{'lib/A.pm':'package A;'+enable+'sub f {my $x; $x+1;}1;'}],
 ['hook-left-to-right',enable+'my $x="bad";my $y=5;$SIG{__WARN__}=sub {$y=10;};print $x+$y;',{}],
 ['two-pv-warning-order',enable+'my $x="left";my $y="right";$SIG{__WARN__}=sub {print $_[0];};print $x+$y;',{}],
 ['right-undef-after-left',enable+'my $x=5;my $y;$SIG{__WARN__}=sub {$x=10;};print $x+$y;',{}],
 ['hook-right-before-left',enable+'my $x=5;my $y="bad";$SIG{__WARN__}=sub {$x=10;};print $x+$y;',{}],
];
for(const [name,code,modules]of cases)test('M41 warning context '+name,async()=>{
 const ref=reference('context-'+name,code,modules);assert.equal(ref.status,0,ref.stderr);
 const x=await ExecutionSession.create(metadata,imageText,[source(code),...Object.entries(modules).map(([name,body])=>({...source(body,name),kind:'module'}))],{maxTstates:220_000_000});
 const r=run(x);assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
