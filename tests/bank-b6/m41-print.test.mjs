import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m41/reference.mjs';
const enable='BEGIN {${^WARNING_BITS}=pack("H*","0000000000000000000004");}';
const fatal='BEGIN {${^WARNING_BITS}=pack("H*","000000000000000000000c");}';
const cases=[
 ['undef',enable+'print undef;'],
 ['variable',enable+'my $x;print $x;'],
 ['sequence',enable+'my ($x,$y);print "a",$x,"b",$y,"c";'],
 ['hook-order',enable+'my $x;$SIG{__WARN__}=sub {print "hook:",$_[0]};print "before",$x,"after";'],
 ['hook-mutation',enable+'my $x;$SIG{__WARN__}=sub {$x="changed";};print "before",$x,"after:",$x;'],
 ['fatal',fatal+'my $x;eval {print "before",$x,"after";};print $@;'],
 ['warn-expression','sub f {return warn "message\\n";}print f();'],
 ['explicit-not-suppressed','BEGIN {${^WARNING_BITS}="";}warn "still printed\\n";'],
 ['version','use v5.36;BEGIN {print unpack("H*",${^WARNING_BITS});}my $x;print $x;'],
];
for(const [name,code]of cases)test('M41 print warning '+name,async()=>{
 const ref=reference(name,code);assert.equal(ref.status,0,ref.stderr);
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200_000_000});const r=run(x);
 assert.equal(r.status,'normal',JSON.stringify({err:r.stderr,exit:r.exitCode,t:r.tstates}));assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
