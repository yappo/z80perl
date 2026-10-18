import test from 'node:test';
import assert from 'node:assert/strict';
import {fixture,add,pause,owners,release} from './fixture.mjs';
import {reference} from '../../tools/m39/reference.mjs';
const cases=[
 ['cache-class','package A;sub DESTROY{print "D";}package main;my $s="12.5";my $r=bless \\$s,"A";print $s+1,":",ref($r),":";my $t=$s;print $t+1,":",ref(\\$t),":";'],
 ['same-string-operands','my $s="12.5";print $s==$s,":",$s+$s,":",$s;'],
 ['cache-copy-mutation','my $s="0012";print $s+1,":",$s,":";my $t=$s;substr($s,0,4)="0024";print $s+1,":",$t+1,":",$t,":";substr($t,0,2)="9";print $t+0,":",$t;'],
 ['cache-alias','my @a=("12.5");sub f{print $_[0]+1;$_[0]="14.25";print $_[0]+1;}print $a[0]+1;f($a[0]);print $a[0]+1;sub g{print $_[0]+0;$_[0]="24";}my $s="1234";g(substr($s,1,2));print $s+0;'],
 ['cache-pos','my $s="12345";$s=~m/23/g;print pos($s),":",$s+1,":",pos($s),":";my $t=$s;print $t+2,":",$t;'],
 ['cache-local','our $s="12.5";print $s+1;{local $s="24.5";print $s+1;}print $s+1;eval{$s="36.5";die "x\\n"};print $s+1;'],
 ['temporary-escape','sub capture{return \\$_[0]}my $n=1.25;my $r=capture($n+2);print $n+3,":",$$r,":";$$r="kept";print $n+4,":",$$r;my @a=($n+1,$n+2,$n+3);print join(":",@a);'],
 ['temporary-class','package A;sub DESTROY{print "D",1.5+2.25,":";}package main;sub c{return bless \\$_[0],"A";}my $n=1.25;my $r=c($n+1);print $n+2,":",$$r,":";$r=undef;print $n+3;'],
];
for(const [name,code] of cases)test('M39 optimized ownership '+name,()=>{
 const ref=reference('optimization-ownership-'+name,code);assert.equal(ref.status,0,ref.stderr);
 const f=fixture([code],add+'\nlive:\nNOP',{pages:256,maxTstates:250_000_000});pause(f);owners(f);release(f);
 const r=f.machine.result();assert.equal(Buffer.from(r.stdout).toString(),ref.stdout);assert.equal(Buffer.from(r.stderr).toString(),ref.stderr);
});
