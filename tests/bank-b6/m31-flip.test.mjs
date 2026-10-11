import test from 'node:test';
import assert from 'node:assert/strict';
import {cases,reference} from '../../tools/m31/flip-reference.mjs';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
for(const [name,code,modules={}] of cases)test('M31 fixed Perl: '+name,async()=>{
 const ref=reference(name,code,modules),a=await ExecutionSession.create(metadata,imageText,[source(code),...Object.entries(modules).map(([name,code])=>({...source(code,name),kind:'module'}))],{maxTstates:100_000_000});
 const r=run(a);assert.equal(r.status,ref.status===0?'normal':'abnormal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});

for(const [name,code] of [
 ['root','my $i=0;for(1..4){my $r=(++$i==1 .. $i==3);print "[",$r,"]"}'],
 ['closure','sub make{my $i=0;return sub{my $r=(++$i==1 .. $i==3);print "[",$r,"]"}}my $a=make();$a->();$a->();$a->();'],
 ['constant','for(my $i=0;$i<4;$i++){$.=$i;my $r=(1..2);print "[",$r,"]"}'],
])test('M31 range state survives save/restore: '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:100_000_000});a.start();
 a.machine.advance(100_000_000,m=>Buffer.from(m.stdout).toString().includes('[1]'));
 assert.equal(a.machine.done,false);a.pause();run(a,'boundary');
 const b=await ExecutionSession.restore(metadata,imageText,await a.save());
 const first=run(a),second=run(b),ref=reference('flip-snapshot-'+name,code);
 assert.equal(first.status,'normal',first.stderr);assert.equal(first.stdout,ref.stdout);assert.equal(first.stderr,ref.stderr);
 assert.equal(second.stdout,first.stdout);assert.equal(second.tstates,first.tstates);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());
 assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
test('M31 range owners are balanced at every OP boundary',async()=>{
 const code='sub f{$_[0]...$_[1]}print scalar f(1,0);print scalar f(0,1);$.=2;print scalar(2..2);';
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:100_000_000});
 let steps=0,r;
 do{r=run(a,'op');assert.notEqual(r.status,'timeout');assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);assert(++steps<300);}while(r.status==='paused');
 const ref=reference('flip-boundaries',code);assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);assert(steps>10);
});
for(const [name,code] of [['root','my $x=1;print scalar($x..$x);'],['cv','sub f{$_[0]..$_[1]}print scalar f(1,1);']])
 for(const allocator of ['V32_NAMESPACE','VC_NAMESPACE'])test('M31 range allocation failure releases state: '+name+' '+allocator,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:100_000_000});a.start();
 a.machine.advance(100_000_000,m=>m.phase===3&&m.memory.peekCpu(s.X32_OP,1)[0]===112&&!m.cpu.getState().queueDepth);
 assert.equal(a.machine.done,false);
 const at=s[allocator]+4,prior=a.memory.peekCpu(at,4);for(let i=0;i<4;i++)a.memory.write(at+i,0);
 a.machine.run();for(let i=0;i<4;i++)a.memory.write(at+i,prior[i]);
 assert.equal(a.machine.exitCode,7);assert.equal(a.machine.fault,null);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
