import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m42/reference.mjs';
for(const [name,code]of [
 ['begin','BEGIN {eval {require "not-here.pm"};print length($@)>0?1:0;}print "ok";'],
 ['condition','BEGIN {if(eval {require "not-here.pm"}) {print "bad"}else{print "ok"}}'],
 ['nested','BEGIN {eval {eval {require "not-here.pm"};print "inner";die "outer\\n"};print $@;}'],
 ['uncaught','BEGIN {require "not-here.pm"}print "bad";'],
])test('M42 require in compiler fragment '+name,async()=>{
 const ref=reference('fragment-'+name,code);
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:220_000_000});const r=run(x);
 assert.equal(r.status,ref.status?'abnormal':'normal');assert.equal(r.stdout,ref.stdout);
 if(!ref.status)assert.equal(r.stderr,ref.stderr);else assert.match(r.stderr,/BEGIN failed--compilation aborted/);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
for(const [name,body]of [
 ['loaded-module','BEGIN {eval {require "absent.pm"};print "caught";}sub f {7}1;'],
 ['failed-child','BEGIN {eval {require "Broken.pm"};print length($@)>0?"caught":"bad";}sub f {7}1;'],
])test('M42 nested fragment '+name,async()=>{
 const code='require Sample;print Sample::f();';
 const modules={'lib/Sample.pm':'package Sample;'+body,'lib/Broken.pm':'die "broken\\n";'};
 const ref=reference('nested-fragment-'+name,code,modules);
 const inputs=Object.entries(modules).map(([name,code])=>({...source(code,name),kind:'module'}));inputs.push(source(code));
 const x=await ExecutionSession.create(metadata,imageText,inputs,{maxTstates:220_000_000});const r=run(x);
 assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
