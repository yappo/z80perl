import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m41/reference.mjs';
const enable='BEGIN {${^WARNING_BITS}="\\x04";}';
const cases={
 unavailable:enable+'my $c;{my $x=7;$c=sub {eval q{$x++}};}print $c->(),":",$c->();',
 available:enable+'my $x=7;print eval q{$x++},":",$x;',
 unused:enable+'my $c;{my $x=7;$c=sub {eval q{1}};}print $c->();',
 fatal:'BEGIN {${^WARNING_BITS}="\\x0c";}my $c;{my $x=7;$c=sub {eval q{$x++}};}my $r=$c->();print defined($r)?1:0,":",$@;',
 hook:enable+'my $c;{my $x=7;$c=sub {eval q{$x++}};}$SIG{__WARN__}=sub {print "hook:",$_[0]};print $c->();',
};
for(const [name,code]of Object.entries(cases))test('M41 eval closure '+name,async()=>{
 const ref=reference('closure-'+name,code);assert.equal(ref.status,0,ref.stderr);
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:220_000_000});const r=run(x);
 assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
