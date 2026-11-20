import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from './fixture.mjs';
import {checkBankOwnership,readU32} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m33/reference.mjs';
const snapshots=[
 ['local-glob','our $x=3;{local *x;$x=7;print "ready"}print $x;',2,m=>Buffer.from(m.stdout).toString()==='ready'],
 ['tail-call','sub g{print $_[0];return 7}sub f{goto &g}print f(3);',129,()=>true],
 ['slot','our @x=(2,3);my $r=*x{ARRAY};print @$r;',130,()=>true],
 ['nested-warn-hook','sub f(){1}sub g(){2}$SIG{__WARN__}=sub{print "W:",$_[0];*g=sub{3};};*f=sub{4};',2,m=>Buffer.from(m.stdout).toString().startsWith('W:')],
 ['warn-hook','sub f(){1}$SIG{__WARN__}=sub{print "W:",$_[0]};*f=sub{2};my $r=\\&f;print $r->();',2,m=>readU32(m.memory.peekCpu(s.HK32_FRAMES,4))!==0],
 ['stub','my $r=\\&f;*f=sub{7};print "ready";*f=sub{8};print $r->();',2,m=>Buffer.from(m.stdout).toString()==='ready'],
 ['stash','package P;sub f{7}package main;my $h=*P::{HASH};print "ready";my $r=*{$h->{f}}{CODE};print $r->();',2,m=>Buffer.from(m.stdout).toString()==='ready'],
];
for(const [name,code,op,ready] of snapshots)test('M33 saves and resumes '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:100_000_000});a.start();
 a.machine.advance(100_000_000,m=>m.phase===3&&m.memory.peekCpu(s.X32_OP,1)[0]===op&&ready(m));
 assert.equal(a.machine.done,false);a.pause();run(a,'boundary');
 const b=await ExecutionSession.restore(metadata,imageText,await a.save());
 const first=run(a),second=run(b),ref=reference('snapshot-'+name,code);
 assert.equal(first.status,'normal',first.stderr);assert.equal(first.stdout,ref.stdout);assert.equal(first.stderr,ref.stderr);
 assert.equal(second.tstates,first.tstates);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());assert.deepEqual([...b.machine.stdout],ref.stdoutBytes);
 assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
for(const [name,code,pc,space] of [
 ['glob slots','my $n="dynamic";*{$n}=sub{7};','GLOBAL32_CREATE','V32_NAMESPACE'],
 ['package parent','my $n="Deep::Child::f";*{$n}=sub{7};','PACKAGE32_STASH','BF_NAMESPACE'],
 ['scalar slot','my $r=*empty{SCALAR};','GLOB32_SLOT_SELECTED','V32_NAMESPACE'],
 ['stub','my $r=\\&f;','SYMBOLREF42_CODE_SLOT','V32_NAMESPACE'],
 ['warning','sub f(){1}$SIG{__WARN__}=sub{print $_[0]};*f=sub{2};','GLOBWARN32_MESSAGE','V32_NAMESPACE'],
 ['tail pad','sub g{7}sub f{goto &g}print f();','FORWARD32_RUN','V32_NAMESPACE'],
])test('M33 allocation failure during '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:100_000_000});a.start();
 a.machine.advance(100_000_000,m=>m.phase===3&&!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===s[pc]&&m.memory.locate(s[pc]).page===image.kernel.symbolPages[pc]+((s[pc]>>>12)-2));
 assert.equal(a.machine.done,false,pc);assert.equal(a.machine.cpu.getState().registers.pc,s[pc]);
 for(let i=0;i<4;i++)a.memory.write(s[space]+4+i,0);
 a.machine.run();assert.equal(a.machine.exitCode,7);assert.equal(a.machine.fault,null);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
test('M33 tail calls keep the Perl frame count bounded',async()=>{
 const code='sub f{if($_[0]){$_[0]--;goto &f}return 7}my $n=200;print f($n),":",$n;';
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:250_000_000});
 let max=0,r=run(a,'compile');while(r.status==='paused'){
  r=run(a,'op');max=Math.max(max,r.execution?.calls?.length??0);
 }
 assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,'7:0');assert.equal(max,1,`${max} call frames`);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
test('M33 compiler and runtime publication scratch do not overlap parser state',()=>{
 const ranges=[['global',s.GS32_TABLE,s.GS32_PREFIX_SIZE+2],['lookahead token',s.LA32_TOKEN,s.LA32_TOKEN+2],['package',s.PG32_ACTIVE,s.PG32_LAST+1],['parser',s.PS32_INLINE,s.PS32_INLINE+512]];
 for(let i=0;i<ranges.length;i++)for(let j=i+1;j<ranges.length;j++)assert.ok(ranges[i][2]<=ranges[j][1]||ranges[j][2]<=ranges[i][1],`${ranges[i][0]} overlaps ${ranges[j][0]}`);
});
