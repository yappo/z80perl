import test from 'node:test';import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m41/reference.mjs';
const warn='BEGIN {${^WARNING_BITS}="U" x 21;}';
for(const[name,body]of [
 ['hole','my @a;print $a[0]+1;'],
 ['undef','my @a=(undef);print $a[0]+1;'],
 ['negative','my @a=(undef);print $a[-1]+1;'],
 ['large','my @a;print $a[65536]+1;'],
 ['line','my @a;\nprint $a[2]+1;'],
 ['two','my @a;print $a[1]+$a[2];'],
 ['off','BEGIN{${^WARNING_BITS}="";}my @a;print $a[0]+1;'],
 ['hook','my @a;$SIG{__WARN__}=sub{print "W:",$_[0];$a[0]=9};print $a[0]+1;'],
 ['fatal','BEGIN{${^WARNING_BITS}="\\xff" x 21;}my @a;eval {print $a[0]+1;};print $@;'],
])test('M56 element warning '+name,async()=>{
 const code=warn+body,p=reference('m56-element-'+name,code);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000});const r=run(a);
 assert.equal(r.exitCode===0,p.status===0,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
