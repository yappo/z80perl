// Preserve remaining original-module gaps without counting them as passes.
import fs from 'node:fs';
import {ExecutionSession} from '../../build/bank/tools.mjs';
import {reference} from './reference.mjs';
const imageText=fs.readFileSync('build/bank/runtime/image.json','utf8');
const metadata=JSON.parse(fs.readFileSync('build/bank/runtime/runtime.json'));
const cases=[
 ['stash-constant-call','BEGIN {$P::{C}=\\7} print P::C();'],
 ['stash-constant-strict','BEGIN {$^H|=512;$P::{C}=\\7} package P;print C;'],
 ['stash-reference-constant','BEGIN {my $x;$P::{C}=\\\\$x} package P;print ref(C),":",defined(${+C})?1:0;'],
 ['stash-code-call','BEGIN {$P::{f}=sub {7}}print P::f();'],
 ['package-alias','package A;our $x=2;package B;our $x=7;package main;*A::=*B::;print $A::x;my $n="A::x";print $$n;'],
 ['retained-compiled-glob','my $x=7;$P::{C}=\\$x;eval {print P::C()};print $@;'],
 ['array-reference-constant','BEGIN {my $a=[7,8];$P::{C}=\\$a}my $r=P::C();print ref($r),":",$r->[1];'],
 ['hash-reference-constant','BEGIN {my $h={x=>7};$P::{C}=\\$h}my $r=P::C();print ref($r),":",$r->{x};'],
];
const results=[];
for(const [name,code] of cases){
 const ref=reference('symbol-gap-'+name,code);
 const x=await ExecutionSession.create(metadata,imageText,[{name:'case.pl',bytes:Buffer.from(code)}],{maxTstates:180_000_000});x.start();while(x.status==='running')x.advance();
 const r=x.observe(),actual={status:r.status,stdout:r.stdout,stderr:r.stderr,tstates:r.tstates};
 results.push({name,code,reference:ref,actual,equal:ref.stdout===actual.stdout&&ref.stderr===actual.stderr&&actual.status===(ref.status?'abnormal':'normal')});
}
const result={imageSha256:metadata.imageSha256,results};
fs.writeFileSync(`build/m42/symbol-gaps-${metadata.imageSha256.slice(0,8)}.json`,JSON.stringify(result,null,2)+'\n');console.log(JSON.stringify(result,null,2));
