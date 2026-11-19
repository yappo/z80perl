import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
for(const[name,code]of[
 ['wide','my$x="\\\"".chr(0x100)."\\\"";my$y=eval$x;print length($y),":",ord($y),":",$@;'],
 ['upgraded-latin1','my$x="\\\"".chr(0xe9)."\\\"";utf8::upgrade($x);my$y=eval$x;print length($y),":",ord($y),":",$@;'],
 ['bytes','BEGIN{$^H|=8;}my$x="\\\"".chr(0x100)."\\\"";my$y=eval$x;print length($y),":",unpack("H*",$y),":",$@;'],
 ['raw-source-hint','BEGIN{$^H|=8388608;}my$x=pack("C*",34,196,128,34);my$y=eval$x;print length($y),":",ord($y),":",$@;'],
 ['hint-preserved','my$h;my$x="BEGIN {\\$h=\\$^H;}\\\"".chr(0x100)."\\\"";my$y=eval$x;print length($y),":",($h&8388608),":",$@;'],
 ['hint-cleared','my$x="BEGIN {\\$^H &= ~8388608;}\\\"".chr(0x100)."\\\"";my$y=eval$x;print length($y),":",ord($y),":",$@;'],
 ['slice','my$x="prefix\\\"".chr(0x100)."\\\"suffix";my$y=eval substr($x,6,3);print length($y),":",ord($y),":",$@;'],
 ['identifier','my$n=chr(0x100);my$x="my \\$".$n."=7;\\$".$n;print eval($x),":",$@;'],
])test('M59 eval source character attribute '+name,async()=>{
 const p=reference('m59-eval-source-'+name,code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:180000000}),r=run(a);
 assert.equal(r.exitCode,p.status,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
