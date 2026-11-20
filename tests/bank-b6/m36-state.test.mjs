import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {measureCapacity} from '../../tools/bank/capacity.mjs';
import {reference} from '../../tools/m36/reference.mjs';
function at(m,label){return !m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===s[label]&&m.memory.locate(s[label]).page===image.kernel.symbolPages[label]+((s[label]>>>12)-2);}
const snapshots=[
 ['pattern-parser','my $r=qr/(a|ab)c/;print "abc" =~ $r?1:0;','REGEX36_ALTERNATIVE',1,'compile'],
 ['backtracking','my $r=qr/(a|ab)c/;print "abc" =~ $r?1:0;','MATCH36_FAIL',3,'match'],
 ['captures','"a" =~ /(a)/;sub f{"b" =~ /(b)/;print "ready"}f();print $1;',null,3,null],
];
for(const [name,code,label,phase,mode] of snapshots)test('M36 saves and resumes '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200_000_000});a.start();
 a.machine.advance(200_000_000,m=>m.phase===phase&&(label?at(m,label):m.memory.peekCpu(s.X32_OP,1)[0]===2&&Buffer.from(m.stdout).toString().endsWith('ready')));
 assert.equal(a.machine.done,false,label);a.pause();if(!label)run(a,'boundary');
 const capacity=measureCapacity(a.memory,s);
 if(!label)assert.equal(capacity.physical.wholePageKinds['file I/O scratch'],1);
 if(mode)assert.equal(a.observe().regex.mode,mode);
 const b=await ExecutionSession.restore(metadata,imageText,await a.save());const first=run(a),second=run(b),ref=reference('snapshot-'+name,code);
 assert.equal(first.status,'normal',first.stderr);assert.equal(first.stdout,ref.stdout);assert.equal(first.stderr,ref.stderr);
 assert.equal(second.tstates,first.tstates);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());
 assert.equal(b.observe().regex,null);
 if(!label)assert.equal(measureCapacity(b.memory,s).physical.wholePageKinds['file I/O scratch']??0,0);
 assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
for(const [name,code,pc,space] of [
 ['program','my $p="a";print "a" =~ $p;','REGEX36_COMPILE','VC_NAMESPACE'],
 ['regex-value','my $p="a";print "a" =~ $p;','REGEX36_NEW','V32_NAMESPACE'],
 ['arena','print "a" =~ /a/;','REGEX37_MATCH','VC_NAMESPACE'],
 ['result','print "a" =~ /a/;','MATCH36_MATCHED','VC_NAMESPACE'],
 ['capture-state','print "a" =~ /(a)/;','REGEX36_PUBLISH','V32_NAMESPACE'],
 ['qr-object','my $r=qr/a/;print "a" =~ $r;','REGEX36_QR_OBJECT','V32_NAMESPACE'],
])test('M36 allocation failure during '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:100_000_000});a.start();
 a.machine.advance(100_000_000,m=>m.phase===3&&at(m,pc));assert.equal(a.machine.done,false,pc);assert.equal(a.machine.cpu.getState().registers.pc,s[pc]);
 for(let i=0;i<4;i++)a.memory.write(s[space]+4+i,0);
 a.machine.run();assert.equal(a.machine.exitCode,7,JSON.stringify(a.machine.result()));assert.equal(a.machine.fault,null);
 assert.equal(a.memory.peekCpu(s.R36_ACTIVE_PAGE,2).every(b=>b===0),true);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
