import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const cases=[
 ['bare','$_=3;print defined;$_=undef;print defined?1:0;'],
 ['parentheses','$_=0;print defined();$_=undef;print defined()?1:0;'],
 ['grep','my$cmd="tests";my$arg=undef;my@args=grep {defined} ($cmd,$arg);print join ":",@args;'],
 ['values','my@a=grep {defined} (undef,0,"",2);print scalar(@a),":",join ":",@a;'],
 ['map','print join ":",map {defined?1:0} (undef,0,"",[]);'],
 ['modifier','for (undef,0,2){print "d" if defined;}'],
 ['local','$_=7;{local$_;print defined?1:0;}print defined;'],
 ['package','$_=0;package Other;print defined;'],
 ['explicit','$_=undef;my$x=3;print defined $x,":",defined($x),":",defined(undef)?1:0;'],
 ['short-circuit','$_=0;print defined && "yes";$_=undef;print defined || "no";'],
];
for(const[name,code]of cases)test('M59 defined default '+name,async()=>{
 const p=reference('m59-defined-default-'+name,code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:150000000}),r=run(a);
 assert.equal(r.exitCode,p.status,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
