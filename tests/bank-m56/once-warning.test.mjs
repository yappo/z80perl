import test from 'node:test';import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m41/reference.mjs';
const warn='BEGIN {${^WARNING_BITS}="U" x 21;}';
for(const[name,body]of [
 ['once','$OnlyOnce=1;print "ok";'],
 ['twice','$x=1;print $x;'],
 ['sigils','$x=1;@x=(2);print "ok";'],
 ['underscore','$_unused=1;print "ok";'],
 ['our','our $x=1;print "ok";'],
 ['our-order','our $x;our $y;$x=1;print "ok";'],
 ['sub-before','sub X{1}$X=1;print "ok";'],
 ['sub-after','$X=1;sub X{1}print "ok";'],
 ['our-after','$X=1;our $X;print "ok";'],
 ['eval-existing','$X=1;eval q{$X=2};print "ok";'],
 ['qualified','$A::x=1;print "ok";'],
 ['sub','sub f{$X=1}print "ok";'],
 ['off','BEGIN{${^WARNING_BITS}="";}$X=1;print "ok";'],
 ['hook','BEGIN{$SIG{__WARN__}=sub{print "W:",$_[0]}}$X=1;print "ok";'],
 ['fatal','BEGIN{${^WARNING_BITS}="\\xff" x 21;}$X=1;print "bad";'],
])test('M56 once warning '+name,async()=>{
 const code=warn+body,p=reference('m56-once-'+name,code);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000});const r=run(a);
 assert.equal(r.exitCode===0,p.status===0,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
