import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const cases=[
 ['bare','$_=[];print ref;$_=7;print ":",ref;'],
 ['parentheses','$_={};print ref();$_=undef;print ":",ref();'],
 ['grep','my@a=(1,[],{});print scalar(grep(ref,@a)),":",join ":",sort(grep(!ref,@a));'],
 ['map','print join ":",map {ref} (undef,[],{},sub{});'],
 ['local','$_=[];{local$_={};print ref;}print ":",ref;'],
 ['package','$_=[];package Other;print ref;'],
 ['blessed','$_=bless {},"Example";print ref;'],
 ['explicit','$_=[];my$x={};print ref $x,":",ref($x);'],
 ['our-reference','package A;my$r=\\our$x;$x=7;print ref($r),":",$$r;'],
];
for(const[name,code]of cases)test('M59 ref default '+name,async()=>{
 const p=reference('m59-ref-default-'+name,code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:150000000}),r=run(a);
 assert.equal(r.exitCode,p.status,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
test('M59 omitted unary operands preserve OP source locations',async()=>{
 const code='$_=[];\nprint ref;\nprint defined;\nprint ref();\nprint defined();\nmy$x;\nprint defined(tied($x))?1:0;\n';
 const p=reference('m59-default-locations',code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:150000000});run(a);
 const r=a.observe({maxRows:1024});assert.equal(r.exitCode,p.status,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.deepEqual(r.issues,[]);assert.deepEqual(r.ops.filter(o=>!o.line),[]);
 for(const[kind,lines]of [[82,[2,4]],[39,[3,5,7]],[158,[7]]])assert.deepEqual(r.ops.filter(o=>o.kind===kind).map(o=>o.line),lines);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
