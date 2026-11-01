import test from 'node:test';
import assert from 'node:assert/strict';
import {spawnSync} from 'node:child_process';
import {ExecutionSession,imageText,metadata,source,run,s,image} from '../bank-b6/fixture.mjs';
import {checkBankOwnership,inspectBankRecords,readU32} from '../../tools/shared/bank-inspect.mjs';
const cases=[
 ['collision, growth, deletion and replacement',`my %h;for(1..40){$h{"key".$_}=$_} $h{Aa}=71;$h{'B@'}=72;for(1..20){delete $h{"key".$_}}for(1..20){$h{"new".$_}=$_+40}my $sum=0;for(values %h){$sum+=$_} print "$sum:",$h{Aa},":",$h{'B@'},":",scalar(keys %h),"\\n";$h{Aa}=90;print $h{Aa},":",$h{'B@'},"\\n";`],
 ['Unicode keys and whole-hash replacement',`my %h;for(1..20){$h{"key".$_}=$_}my $a=chr(233);my $b=$a;utf8::upgrade($b);$h{$a}=4;print $h{$b},":"; $h{$b}=5;delete $h{key1};print $h{$a},":";my %g=%h;%h=(ok=>8);print $g{$a},":",$h{ok},"\\n";`],
 ['empty inheritance and later method changes',`package A;our @ISA;package main;print defined(A->can("f"))?1:0;{*A::f=sub{7}}print A->f();@A::ISA=("B");package B;sub g{8}package main;print A->g();local @A::ISA;print defined(A->can("g"))?1:0;print "\\n";`],
];
for(const [name,code] of cases)test('M53 common optimization: '+name,async()=>{
 const ref=spawnSync('build/m0/reference/perl-5.44.0/perl',['-e',code]);assert.equal(ref.status,0,String(ref.stderr));
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:450000000});const r=run(a);
 assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,String(ref.stdout));assert.equal(r.stderr,String(ref.stderr));
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
 const {all}=inspectBankRecords(a.memory,s);assert([...all.get('VC').values()].some(r=>r.bytes[14]&2),'an indexed table exists');
});
test('M53 index construction saves and resumes with its unpublished buffer',async()=>{
 const code='my %h;for(1..12){$h{"key".$_}=$_}print $h{key12},"\\n";';
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000});a.start();
 a.machine.advance(200000000,m=>m.phase===3&&!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===s.HX_BUILD_ROW&&m.memory.locate(s.HX_BUILD_ROW).page===image.kernel.symbolPages.HX_BUILD_ROW+((s.HX_BUILD_ROW>>>12)-2));
 assert.equal(a.machine.done,false);assert(readU32(a.memory.peekCpu(s.HX_NEW,4))>0);
 a.pause();run(a,'boundary');const b=await ExecutionSession.restore(metadata,imageText,await a.save());const r=run(a),q=run(b);
 assert.equal(r.stdout,'12\n');assert.equal(r.exitCode,0,r.stderr);assert.equal(q.tstates,r.tstates);assert.equal(q.stdout,r.stdout);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());
 assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
