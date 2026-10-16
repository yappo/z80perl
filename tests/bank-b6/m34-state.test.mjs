import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from './fixture.mjs';
import {checkBankOwnership,readU32} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m34/reference.mjs';
const snapshots=[
 ['parent-change','package A;sub f{7}package B;our @ISA=("A");package main;print "ready";print B->f();',2,m=>Buffer.from(m.stdout).toString()==='ready'],
 ['local-isa','package A;sub f{7}package B;sub f{8}package C;our @ISA=("A");package main;{local @C::ISA=("B");print "ready";print C->f()}print C->f();',2,m=>Buffer.from(m.stdout).toString()==='ready'],
 ['native-code','my $r=UNIVERSAL->can("isa");print "ready";print $r->([],"ARRAY");',2,m=>Buffer.from(m.stdout).toString()==='ready'],
 ['super-call','package A;sub f{print "ready";return 7}package B;our @ISA=("A");sub f{my $s=shift;return $s->SUPER::f()+1}package main;print B->f();',2,m=>Buffer.from(m.stdout).toString()==='ready'],
 ['version-error','package A;our $VERSION=1;package main;eval{A->VERSION(2)};print "ready";print $@;',2,m=>Buffer.from(m.stdout).toString()==='ready'],
];
for(const [name,code,op,ready] of snapshots)test('M34 saves and resumes '+name,async()=>{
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
 ['native installation','print 1;','UNIVERSAL34_INSTALL','V32_NAMESPACE'],
 ['inheritance order','package A;sub f{7}package B;our @ISA=("A");package main;print B->f();','MRO34_BUILD','V32_NAMESPACE'],
 ['inheritance stack','package A;sub f{7}package B;our @ISA=("A");package main;print B->f();','MRO34_BUILD','VC_NAMESPACE'],
 ['native return','print UNIVERSAL::isa([],"ARRAY");','UNIVERSAL34_TRUE','V32_NAMESPACE'],
 ['version message SV','package A;our $VERSION=1;package main;A->VERSION(2);','UNIVERSAL34_MESSAGE_APPEND','V32_NAMESPACE'],
 ['version message','package A;our $VERSION=1;package main;A->VERSION(2);','UNIVERSAL34_MESSAGE_APPEND','BF_NAMESPACE'],
])test('M34 allocation failure during '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:100_000_000});a.start();
 a.machine.advance(100_000_000,m=>(pc==='UNIVERSAL34_INSTALL'||m.phase===3)&&!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===s[pc]&&m.memory.locate(s[pc]).page===image.kernel.symbolPages[pc]+((s[pc]>>>12)-2));
 assert.equal(a.machine.done,false,pc);assert.equal(a.machine.cpu.getState().registers.pc,s[pc]);
 for(let i=0;i<4;i++)a.memory.write(s[space]+4+i,0);
 a.machine.run();assert.equal(a.machine.exitCode,7);assert.equal(a.machine.fault,null);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
