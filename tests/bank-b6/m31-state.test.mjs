import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership,readU32} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m31/reference.mjs';
const cases=[
 ['do','my @a=do{print "ready";(1..20)};print @a;',104,()=>true],
 ['slice','my @a=(1..6);print @a[4,2,1];',107,m=>readU32(m.memory.peekCpu(s.X32_SLICE_INDEX,4))===1],
 // REPEAT doubles the initialized prefix. Pause with half of the 16 bytes copied.
 ['repeat','print "abcd" x 4;',111,m=>readU32(m.memory.peekCpu(s.X32_JOIN_OFFSET,4))===8&&readU32(m.memory.peekCpu(s.X32_REPEAT_LEFT,4))===8],
 ['range','print 1..8;',114,m=>readU32(Uint8Array.from([...m.memory.peekCpu(s.X32_RANGE_FROM,2),0,0]))===3],
 ['local-slice','my @a=(1);{local @a[0,3]=(7,8);print "ready"}print @a;',2,m=>Buffer.from(m.stdout).toString()==='ready'],
];
for(const [name,code,op,ready] of cases)test('M31 resumes inside '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:100_000_000});a.start();
 a.machine.advance(100_000_000,m=>m.phase===3&&m.memory.peekCpu(s.X32_OP,1)[0]===op&&ready(m));
 assert.equal(a.machine.done,false);assert.equal(a.machine.memory.peekCpu(s.X32_OP,1)[0],op);a.pause();run(a,'boundary');
 const b=await ExecutionSession.restore(metadata,imageText,await a.save());const first=run(a),second=run(b),ref=reference('snapshot-'+name,code);
 assert.equal(first.status,'normal',first.stderr);assert.equal(first.stdout,ref.stdout);assert.equal(first.stderr,ref.stderr);
 assert.equal(second.stdout,first.stdout);assert.equal(second.tstates,first.tstates);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());
 assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
for(const [name,code,op,field] of [
 ['range','print 1..8;',114,'X32_RANGE_FROM'],
 ['slice','my @a=(1,2,3);print @a[0,1,2];',107,'X32_SLICE_INDEX'],
])test('M31 releases owned temporaries on '+name+' allocation failure',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:100_000_000});a.start();
 a.machine.advance(100_000_000,m=>m.phase===3&&m.memory.peekCpu(s.X32_OP,1)[0]===op&&readU32(field==='X32_RANGE_FROM'?Uint8Array.from([...m.memory.peekCpu(s[field],2),0,0]):m.memory.peekCpu(s[field],4))===1&&!m.cpu.getState().queueDepth);
 assert.equal(a.machine.done,false);
 for(let i=0;i<4;i++)a.memory.write(s.V32_NAMESPACE+4+i,0);
 a.machine.run();assert.equal(a.machine.exitCode,7);assert.equal(a.machine.fault,null);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
for(const code of ['my $x;($x,2)[0]=3;','my @a=((1,2)[0,1]);(@a[0])=2;'])test('M31 list slice assignment has Perl acceptance: '+code,async()=>{
 const ref=reference('lvalue-'+Buffer.from(code).toString('hex'),code),a=await ExecutionSession.create(metadata,imageText,[source(code)]);const r=run(a);
 assert.equal(r.status,ref.status===0?'normal':'abnormal');assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
test('M31 rejects an oversized repetition before publishing output',async()=>{
 const code='print "'+'a'.repeat(3000)+'" x 500;';
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{ramPages:256,maxTstates:100_000_000});const r=run(a);
 assert.equal(r.status,'abnormal');assert.equal(r.stdout,'');assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
