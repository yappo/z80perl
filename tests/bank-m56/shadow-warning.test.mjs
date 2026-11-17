import test from 'node:test';import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m41/reference.mjs';
const warn='BEGIN {${^WARNING_BITS}="U" x 21;}';
for(const[name,body]of [
 ['my','my $x;my $x;print "ok";'],
 ['statement','my($x,$x);print "ok";'],
 ['sigils','my $x;my @x;my %x;print "ok";'],
 ['nested','my $x;{my $x;}print "ok";'],
 ['closed','{my $x;}{my $x;}print "ok";'],
 ['function','my $x;sub f{my $x;return 1}print f();'],
 ['our','our $x;our $x;print "ok";'],
 ['outer-our','our $x;{our $x;}print "ok";'],
 ['different-package','our $x;{package A;our $x;}print "ok";'],
 ['my-our','my $x;our $x;print "ok";'],
 ['our-my','our $x;my $x;print "ok";'],
 ['off','BEGIN{${^WARNING_BITS}="";}my $x;my $x;print "ok";'],
 ['hook','BEGIN{$SIG{__WARN__}=sub{print "W:",$_[0]}}my $x;my $x;print "ok";'],
 ['fatal','BEGIN{${^WARNING_BITS}="\\xff" x 21;}my $x;my $x;print "bad";'],
])test('M56 shadow warning '+name,async()=>{
 const code=warn+body,p=reference('m56-shadow-'+name,code);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000});const r=run(a);
 assert.equal(r.exitCode===0,p.status===0,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
