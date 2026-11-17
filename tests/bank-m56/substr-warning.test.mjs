import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m41/reference.mjs';
const warn='BEGIN {${^WARNING_BITS}="U" x 21;}';
const cases=[
 ['offset',warn+'my $s="abc";my $i="bad";print substr($s,$i,1);'],
 ['order',warn+'my $s="abc";my $i="offset";my $n="length";print substr($s,$i,$n);'],
 ['two-args',warn+'my $s="abc";my $i;print substr($s,$i);'],
 ['replacement',warn+'my $s="abc";print substr($s,"bad",1,"Z"),":",$s;'],
 ['hook',warn+'my $i="bad";$SIG{__WARN__}=sub{$i=2};print substr("abc",$i,1),":",$i;'],
 ['fatal','BEGIN{${^WARNING_BITS}="\\xff" x 21;}eval{print substr("abc","bad",1)};print $@;print "alive";'],
 ['off','print substr("abc","bad",1);'],
];
for(const[name,code]of cases)test('M56 substr conversion warning '+name,async()=>{
 const p=reference('m56-substr-'+name,code);assert.equal(p.status,0,p.stderr);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000});const r=run(a);
 assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
