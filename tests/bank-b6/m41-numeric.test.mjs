import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m41/reference.mjs';
const enable='BEGIN {${^WARNING_BITS}=pack("H*","0000000400000000000004");}';
const fatal='BEGIN {${^WARNING_BITS}=pack("H*","0000000c0000000000000c");}';
const cases=[
 ['escaped',enable+'my $x="bad\\n\\t\\0\\x81";print $x+1;'],
 ['long',enable+'my $x="bad" x 30;print $x+1;'],
 ['negate-undef',enable+'my $x;print -$x;'],
 ['negate-string',enable+'my $x="bad";my $y="+abc";my $z="!bad";print -$x,":",-$y,":",-$z;'],
 ['concat',enable+'my $x;print "a".$x;'],
 ['string-compare',enable+'my $x;print $x eq "a";'],
 ['concat-hook',enable+'my $x;$SIG{__WARN__}=sub {$x="changed";};print "a".$x,":",$x;'],
 ['literal',enable+'print "bad"+1;'],
 ['trailing',enable+'my $x="12bad";print $x+1;'],
 ['numeric',enable+'my $x="bad";print $x+1,":",$x+2;'],
 ['uninitialized',enable+'my $x;print $x+1,":",$x+2;'],
 ['both',enable+'my ($x,$y);print $x+$y;'],
 ['compare',enable+'my $x="bad";print $x==1;'],
 ['fatal-bit-without-enable','BEGIN {${^WARNING_BITS}=pack("H*","0000000800000000000008");}my $x="bad";print $x+1;'],
 ['disabled','my $x="bad";print $x+1;'],
 ['global','$^W=1;my $x="bad";print $x+1;'],
 ['fatal',fatal+'my $x="bad";eval {print $x+1;};print "caught:",$@;'],
 ['fatal-undef',fatal+'my $x;eval {$x=$x+1;};print defined($x)?1:0,":",$@;'],
 ['warn-hook',enable+'$SIG{__WARN__}=sub {print "hook:",$_[0]};my $x="bad";print $x+1;'],
 ['hook-mutation',enable+'my $x="bad";$SIG{__WARN__}=sub {$x=7;};print $x+1;'],
 ['hook-die',enable+'$SIG{__WARN__}=sub {die "hook failure\\n";};my $x="bad";eval {print $x+1;};print $@;'],
 ['fatal-hook',fatal+'$SIG{__DIE__}=sub {print "die-hook\\n";};my $x="bad";eval {print $x+1;};print $@;'],
];
for(const [name,code]of cases)test('M41 numeric warning '+name,async()=>{
 const ref=reference(name,code);assert.equal(ref.status,0,ref.stderr);
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200_000_000});const r=run(x);
 assert.equal(r.status,'normal',JSON.stringify({err:r.stderr,exit:r.exitCode,t:r.tstates}));assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
