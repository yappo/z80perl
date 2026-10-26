import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m42/reference.mjs';

const cases=[
 ['short-assign-hash','my %h;my $a=($h{x}||={});$a->{n}=7;print $h{x}{n};my $b;$b//={m=>8};print $b->{m};$b&&={m=>9};print $b->{m};'],
 ['hash-reference','my $h={x=>7};print ${$h}{x};${$h}{x}=8;print $h->{x};'],
 ['array-reference','my $a=[7,8];print ${$a}[1];${$a}[0]=9;print $a->[0];'],
 ['hash-name','%P::h=(x=>7);my $p="P";print ${$p."::h"}{x};${$p."::h"}{x}=8;print $P::h{x};'],
 ['array-name','@P::a=(7,8);my $p="P";print ${$p."::a"}[1];${$p."::a"}[0]=9;print $P::a[0];'],
 ['stash','@P::EXPORT_FAIL=("x");my $p="P";my $f=${$p."::"}{EXPORT_FAIL} && \\@{"$p\\::EXPORT_FAIL"};print $f->[0];'],
 ['nested','my $h={x=>[7]};print ${$h}{x}[0];my $a=[{x=>8}];print ${$a}[0]{x};'],
 ['vivify','my $h;${$h}{x}=7;my $a;${$a}[2]=8;print $h->{x},":",$a->[2];'],
 ['delete','my $h={x=>7};print exists ${$h}{x};print delete ${$h}{x};print exists ${$h}{x}?1:0;'],
 ['strict','BEGIN {$^H|=2}eval {my $n="P::h";print ${$n}{x}};print $@;'],
];
for(const [name,code]of cases)test('M42 indirect element '+name,async()=>{
 const ref=reference('indirect-'+name,code);assert.equal(ref.status,0,ref.stderr);
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200_000_000});const r=run(x);
 assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
