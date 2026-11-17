import test from 'node:test';
import assert from 'node:assert/strict';
import {spawnSync} from 'node:child_process';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
for(const [name,code] of [
 ['numeric cache','my $s="12";my $n=0+$s;my $t="$s";$s=undef;print $t,":",0+$t,":",$n;'],
 ['Unicode payload','my $s=chr(233).chr(256);my $t="$s";$s="x";print length($t),":",ord(substr($t,1,1));'],
 ['independent mutable copy','sub f {$_[0]="changed";print $_[0]}my $s="old";f("$s");print ":",$s;'],
 ['substring snapshot','my $s="abcd";my $t="".substr($s,1,2);substr($s,1,2)="Z";print $t,":",$s;'],
])test('captured string copy keeps '+name,async()=>{
 const ref=spawnSync('build/m0/reference/perl-5.44.0/perl',['-e',code]);assert.equal(ref.status,0,String(ref.stderr));
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:150000000});const r=run(a);
 assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,String(ref.stdout));assert.equal(r.stderr,String(ref.stderr));
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
