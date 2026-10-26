import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m42/reference.mjs';
const enabled='BEGIN {${^WARNING_BITS}=pack("H*","0000000400000000000004");}';
const cases=[];
for(const [name,value]of [['iv','7'],['nv','3.5'],['undef','undef'],['pv','"12"'],['text','"text"']])cases.push([name,'my $x="bad";$SIG{__WARN__}=sub {$x='+value+';};my $n=$x+1;$SIG{__WARN__}=sub{print "W"};print "n=$n;d=",defined($x)?1:0,";t=",$x?1:0,";x=",$x,";n2=",0+$x;']);
cases.push(
 ['later','my $x="left";my $y="right";$SIG{__WARN__}=sub {$y=10};print $x+$y;'],
 ['same','my $x="bad";$SIG{__WARN__}=sub {$x=3.5};print $x+$x;'],
 ['prefix','my $x="12bad";$SIG{__WARN__}=sub {$x="text"};print $x+1,":",$x,":",0+$x;'],
 ['hook-die','my $x="bad";$SIG{__WARN__}=sub {die "X\\n"};eval {$x+1};print $@,$x;'],
 ['initial-undef','my $x;$SIG{__WARN__}=sub {$x=7};print $x+1,":",$x;'],
 ['cross-undef','my $x;my $y="bad";$SIG{__WARN__}=sub {$y=10};print $x+$y;'],
 // Mutating this rand operand to IV crashes the pinned native Perl. Keep that
 // reproducer in the development record, rather than treating a signal as a result.
 ['rand','my $x="bad";my $seen=0;srand(7);$SIG{__WARN__}=sub {$seen++};print rand($x),":",$seen;'],
 ['copy-private','my $x="bad";$SIG{__WARN__}=sub {$x=7};my $n=$x+1;my $y=$x;$SIG{__WARN__}=sub {print "W"};print defined($y)?1:0,":",$y,":",0+$y;'],
);
for(const [name,body]of cases)test('M42 warning conversion '+name,async()=>{
 const code=enabled+body,ref=reference('conversion-'+name,code);assert.equal(ref.status,0,ref.stderr);
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:250_000_000});const r=run(x);
 if(r.stdout!==ref.stdout||r.stderr!==ref.stderr)console.log({name,expected:ref,actual:{stdout:r.stdout,stderr:r.stderr,status:r.status}});
 assert.equal(r.status,'normal',JSON.stringify({stderr:r.stderr,status:r.status,exit:r.exitCode}));assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
