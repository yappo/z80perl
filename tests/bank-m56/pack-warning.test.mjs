import test from 'node:test';import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m41/reference.mjs';
const warn='BEGIN {${^WARNING_BITS}="U" x 21;}';
for(const[name,body]of [
 ['C','print unpack("H*",pack("C",300));'],
 ['negative','print unpack("H*",pack("C",-1));'],
 ['c','print unpack("H*",pack("c*",-129,128));'],
 ['boundary','print unpack("H*",pack("c*c*",-128,127));'],
 ['unsigned-boundary','print unpack("H*",pack("C*",0,255));'],
 ['multiple','print unpack("H*",pack("a* C2 n C*","ab",256,257,1234,258,259));'],
 ['off','BEGIN{${^WARNING_BITS}="";}print unpack("H*",pack("C",300));'],
 ['hook','my $x=300;my $y=301;$SIG{__WARN__}=sub{print "W:",$_[0];$x=1;$y=2;};print unpack("H*",pack("C*",$x,$y));'],
 ['recursive-hook','$SIG{__WARN__}=sub{print unpack("H*",pack("C",511)),":",$_[0]};print unpack("H*",pack("C2",300,301));'],
 ['die-hook','$SIG{__WARN__}=sub{die "hook\n"};eval{print pack("C",300)};print $@;'],
 ['fatal','BEGIN{${^WARNING_BITS}="\\xff" x 21;}eval{print pack("C",300)};print $@;'],
])test('M56 pack warning '+name,async()=>{
 const code=warn+body,p=reference('m56-pack-'+name,code);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:250000000});const r=run(a);
 assert.equal(r.exitCode===0,p.status===0,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
