import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m39/reference.mjs';
function at(m,label){const c=m.cpu.getState();return !c.queueDepth&&c.registers.pc===s[label]&&m.memory.locate(s[label]).page===image.kernel.symbolPages[label]+((s[label]>>>12)-2);}
for(const [name,code,label,phase] of [
 ['literal','print 1.23456789012345;','N39_PARSE_DIGITS',1],
 ['conversion','my $s="1.23456789012345";print $s+2;','N39_PARSE_DIGITS',3],
 ['arithmetic','my $n=9223372036854775807;print $n*3;','N39_OPERATION',3],
 ['format','my $n=1.23456789012345;print $n;','N39_FORMAT_DIGIT',3],
 ['version','package A;our $VERSION="v1.2.3";package main;print A->VERSION("v1.2.2");','VERSION39_COMPARE_NEXT',3],
])test('M39 saves and resumes '+name,async()=>{
 assert(s[label]!==undefined,label);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:150_000_000});a.start();
 a.machine.advance(150_000_000,m=>m.phase===phase&&at(m,label));assert.equal(a.machine.done,false,label);a.pause();
 const b=await ExecutionSession.restore(metadata,imageText,await a.save());const first=run(a),second=run(b),ref=reference('snapshot-'+name,code);
 assert.equal(first.status,'normal',first.stderr);assert.equal(first.stdout,ref.stdout);assert.equal(first.stderr,ref.stderr);
 assert.equal(second.tstates,first.tstates);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());
 assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
for(const [name,code,label,space,phase] of [
 ['literal-value','print 65536;','N39_MAKE_WIDE','V32_NAMESPACE',1],
 ['arithmetic-value','my $n=32767;print $n+1;','N39_MAKE_WIDE','V32_NAMESPACE',3],
 ['formatted-string','my $n=1.25;my $s="x".$n;print $s;','N39_LOCAL','BF_NAMESPACE',3],
 ['version-parts','my $v=version->new("v1.2.3");','VERSION39_NEW','V32_NAMESPACE',3],
])test('M39 allocation failure during '+name,async()=>{
 assert(s[label]!==undefined,label);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:100_000_000});a.start();
 a.machine.advance(100_000_000,m=>m.phase===phase&&at(m,label));assert.equal(a.machine.done,false,label);
 for(let i=0;i<4;i++)a.memory.write(s[space]+4+i,0);
 a.machine.run();assert.equal(a.machine.exitCode,7,JSON.stringify(a.machine.result()));assert.equal(a.machine.fault,null);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
