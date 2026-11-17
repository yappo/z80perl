import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m41/reference.mjs';
const warn='BEGIN {${^WARNING_BITS}="U" x 21;}';
const cases=[
 ['single',warn+'my $x;print "<$x>";'],
 ['several',warn+'my($x,$y);print "a$x:$y!$x";'],
 ['off','my $x;print "<$x>";'],
 ['defined',warn+'my $x="text";print "<$x>";'],
 ['hook',warn+'my $x;my $n=0;$SIG{__WARN__}=sub{$n++;$x="new";};print "<$x>:$n:$x";'],
 ['fatal','BEGIN{${^WARNING_BITS}="\\xff" x 21;}eval{my $x;print "<$x>"};print $@;print "alive";'],
];
for(const[name,code]of cases)test('M56 interpolation warning '+name,async()=>{
 const p=reference('m56-interpolate-'+name,code);assert.equal(p.status,0,p.stderr);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000});const r=run(a);
 assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
