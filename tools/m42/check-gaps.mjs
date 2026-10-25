// Isolate original-module dependencies; preserve mismatches as evidence.
import fs from 'node:fs';
import {ExecutionSession} from '../../build/bank/tools.mjs';
import {reference} from './reference.mjs';
const cases=[
 ['rand','my $r=rand(1);print $r>=0 && $r<1 ? 1:0;'],
 ['errno-local','local($!, $^E);print 1;'],
 ['caller-db-args','sub f {package DB;my @c=caller(0);package main;print join(",",@DB::args);}f(7,8);'],
 ['array-last-assignment','my @a=(1,2,3,4);$#a=1;print join(",",@a);'],
 ['bare-block-redo','my $i=0;{$i++;redo if $i<3;}print $i;'],
 ['reference-hash-slice','my $h={};my @k=("a","b");@$h{@k}=(7,8);print $h->{a},$h->{b};'],
 ['glob-reference-slot','our @a=(7);my $h=\\%main::;my $r=*{$h->{a}}{ARRAY};print $r->[0];'],
 ['core-die','eval {CORE::die "X\\n"};print $@;'],
 ['implicit-second-arrow' ,'my $a={x=>[7]};print $a->{x}[0];'],
];
const imageText=fs.readFileSync('build/bank/runtime/image.json','utf8'),metadata=JSON.parse(fs.readFileSync('build/bank/runtime/runtime.json'));
const results=[];
for(const [name,code]of cases.filter(([n])=>!process.argv[2]||new RegExp(process.argv[2]).test(n))){
 const ref=reference('gap-'+name,code);
 const x=await ExecutionSession.create(metadata,imageText,[{name:'case.pl',bytes:Buffer.from(code)}],{maxTstates:120_000_000});x.start('run');while(x.status==='running')x.advance();
 const r=x.observe(),actual={status:r.status,exitCode:r.exitCode,stdout:r.stdout,stderr:r.stderr,tstates:r.tstates};
 const item={name,code,reference:ref,actual,equal:actual.stdout===ref.stdout&&actual.stderr===ref.stderr&&actual.status===(ref.status?'abnormal':'normal')};results.push(item);console.log(JSON.stringify(item));
}
fs.writeFileSync('build/m42/dependency-gaps'+(process.argv[3]??'')+'.json',JSON.stringify({imageSha256:metadata.imageSha256,results},null,2)+'\n');
