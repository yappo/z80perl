import test from 'node:test';
import assert from 'node:assert/strict';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const cases=[
 ['braced','my $x="n";my @x=("array");print "${x}[]|${x}[0]|${x}{a}|${x}->[0]|$x[0]\\n";'],
 ['references','my $property="name";my $block={name=>"beta",values=>[4,5]};my $list=[{x=>7}];print "$property=$block->{$property}|$block->{values}[1]|$list->[0]->{x}\\n";'],
 ['nested','my $r={a=>["v"]};my $i=0;print qq{<$r->{a}[$i]>};print "$r->{qq{a}}[0]\\n";'],
 ['ordinary','my %h=(a=>[3]);my @a=({x=>8});print "$h{a}[0]|$a[0]{x}\\n";'],
];
for(const[name,code]of cases)test('M49 interpolation '+name,async()=>{const p=spawnSync(path.resolve('build/m0/reference/perl-5.44.0/perl'),['-e',code]);assert.equal(p.status,0,String(p.stderr));const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000});const r=run(a);assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,String(p.stdout));assert.equal(r.stderr,String(p.stderr));assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);});
