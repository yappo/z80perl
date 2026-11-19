import test from 'node:test';import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m41/reference.mjs';
const warn='BEGIN {${^WARNING_BITS}="U" x 21;}';
for(const [name,body] of [
 ['constant','42;print "ok";'],['last','42;'],['string','"abc";print "ok";'],
 ['dummy','0;1;0.0;1.0;undef;print "ok";'],['string-dummy','"0";"1";print "ok";'],
 ['block','{42;}print "ok";'],['return','sub f{42}print f();'],
 ['sub-prefix','sub f{42;0}print f();'],['folded','2+3;print "ok";'],
 ['branches','if(1){42}else{43}print "ok";'],
 ['dynamic-branches','my $c=1;if($c){42}else{43}print "ok";'],
 ['false-branch','if(0){42}else{43}print "ok";'],
 ['unless','unless(1){42}else{43}print "ok";'],
 ['list','(42,43);print "ok";'],
 ['wide-list','('+Array.from({length:100},(_,i)=>i+2).join(',')+');print "ok";'],
 ['off','BEGIN {${^WARNING_BITS}="";}42;print "ok";'],
 ['hook','BEGIN{$SIG{__WARN__}=sub{print "W:",$_[0]}}42;print "ok";'],
 ['fatal','BEGIN{${^WARNING_BITS}="\\xff" x 21;}42;print "bad";'],
])test('M56 void warning '+name,async()=>{
 const code=warn+body,p=reference('m56-void-'+name,code);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000});const r=run(a);
 assert.equal(r.exitCode===0,p.status===0,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
