import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m42/reference.mjs';
const warning='BEGIN {${^WARNING_BITS}=pack("H*","00000001");}';
const dead='my $r;{my @a=(7);$r=\\$#a;}';
for(const [name,code] of [
 ['few','sub f($){1} f();'],
 ['many','sub f($){1} f(1,2);'],
 ['multiple','sub f($){1} f(); f(1,2);'],
 ['grouped','sub f($){1} f((1,2),3);'],
 ['multiline','sub f($){1}\nf();\nf(1,2);'],
 ['eval','eval q{sub f($){1} f(); f(1,2);};print $@;'],
 ['freed',warning+dead+'$$r=2;print defined($$r)?1:0;'],
 ['freed-increment',warning+dead+'$$r++;'],
 ['freed-compound',warning+dead+'$$r+=2;'],
 ['freed-list',warning+dead+'($$r)=(2);'],
 ['freed-list-order',warning+dead+'my $x=1;my $y=9;$SIG{__WARN__}=sub{print "$x:$y/";};($x,$$r,$y)=(2,3,4);print "$x:$y";'],
 ['freed-list-die',warning+dead+'my $x=1;my $y=9;$SIG{__WARN__}=sub{die "stop\\n"};eval {($x,$$r,$y)=(2,3,4)};print "$x:$y:",$@;'],
 ['freed-update-hook',warning+dead+'$SIG{__WARN__}=sub{print "W"};$$r++;print "ok";'],
 ['freed-twice',warning+dead+'$$r=2;$$r=3;'],
 ['freed-hook',warning+dead+'$SIG{__WARN__}=sub{print "W:",$_[0]};$$r=2;print "ok";'],
 ['freed-die-hook',warning+dead+'$SIG{__WARN__}=sub{die "stop\\n"};eval {$$r=2};print $@;'],
 ['freed-fatal','BEGIN {${^WARNING_BITS}=pack("H*","00000003");}'+dead+'eval {$$r=2};print $@;'],
])test('M42 full diagnostic '+name,async()=>{
 const ref=reference('full-diagnostic-'+name,code),x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:220_000_000});const r=run(x);
 assert.equal(r.status,ref.status?'abnormal':'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});

test('M42 accumulated prototype errors do not hide a later syntax error',async()=>{
 const code='sub f($){1}f(); my $x = ;';
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:220_000_000});const r=run(x);
 assert.equal(r.status,'abnormal');assert.match(r.stderr,/Not enough arguments for main::f/);assert.match(r.stderr,/syntax error/);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
