import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,mutateSnapshot} from './fixture.mjs';
const create=()=>ExecutionSession.create(metadata,imageText,[source('print "a";'),source('print "b";')],{ramPages:64});

test('JSON round trip resumes exactly, retaining typed pages, input cursor, source units and write counts',async()=>{
  const a=await create();run(a,'compile');assert.equal(a.observe().snapshot.available,false);
  await assert.rejects(a.save(),/命令の途中/);
  run(a,'boundary');assert.equal(a.observe().snapshot.available,true);
  const before=a.observe(),saved=await a.save();assert.deepEqual(a.observe(),before);
  const b=await ExecutionSession.restore(metadata,imageText,saved);assert.equal(b.pauseReason,'restored');
  assert.equal(b.machine.cpu.getState().tstates,a.machine.cpu.getState().tstates);
  assert.deepEqual(b.machine.memory.snapshot(),a.machine.memory.snapshot());assert.deepEqual(b.machine.input.snapshot(),a.machine.input.snapshot());
  run(a);run(b);assert.deepEqual(b.machine.result(),a.machine.result());assert.deepEqual(b.machine.memory.snapshot(),a.machine.memory.snapshot());assert.deepEqual(b.associations,a.associations);assert.equal(b.observe().stdout,'ab');
  await assert.rejects(b.save(),/終了/);
});

test('snapshot codec retains an incomplete two-OUT selector setting, not an atomic transaction',async()=>{
  const a=await create(),m=a.machine;
  // Test driver executes real Z80 OUT instructions from reserved RAM.
  m.memory.load(14,0x800,Uint8Array.from([0x3e,0x21,0xd3,0x8a,0x3e,0x80,0xd3,0x8b,0x3e,0,0xd3,0xf2,0x76]));
  const state=m.cpu.getState();state.registers.pc=0xe800;m.cpu.loadState(state);m.pins=m.cpu.getPinsOut();
  while(m.cpu.getState().registers.pc!==0xe804||m.cpu.getState().queueDepth)m.advance(1);
  assert.equal(m.memory.mapping[5],0x21);a.status='paused';
  const saved=await a.save(),b=await ExecutionSession.restore(metadata,imageText,saved);assert.equal(b.machine.memory.mapping[5],0x21);
  run(a);run(b);assert.equal(b.machine.memory.mapping[5],0x8021);assert.deepEqual(b.machine.result(),a.machine.result());
});

test('snapshot rejects corruption, foreign ROM, configuration, unsupported boundaries and source changes',async()=>{
  const a=await create(),saved=await a.save();
  const envelope=JSON.parse(saved);envelope.sha256='0'.repeat(64);await assert.rejects(ExecutionSession.restore(metadata,imageText,JSON.stringify(envelope)),/SHA-256/);
  const mutations=[
    p=>p.abi=21,p=>p.imageSha256='1'.repeat(64),p=>p.machineVersion=2,
    p=>p.machine.memory.pages.find(p=>p.id===0x8000).bytes='00'.repeat(4096),
    p=>p.machine.memory.pages.pop(),p=>p.options.ramPages=128,p=>p.machine.cpu.queueDepth=1,
    p=>p.machine.cpu.iff1=true,p=>p.machine.cpu.halted=true,p=>p.machine.cpu.registers.pc=-1,
    p=>p.machine.input.position=1e6,p=>p.machine.input.bytes='00',p=>p.sources[0].sha256='0'.repeat(64),
    p=>p.machine.observation.writes=[[0,-1]],p=>p.machine.observation.stdout=[256],
    p=>p.associations=[{unitId:1,inputIndex:0,sha256:p.sources[0].sha256,frameEnd:1,tstates:0}],
  ];
  for(const mutate of mutations)await assert.rejects(ExecutionSession.restore(metadata,imageText,await mutateSnapshot(saved,mutate)));
});

test('snapshot preserves already emitted output and resumes without replaying consumed source bytes',async()=>{
  const a=await create();
  while(a.machine.stdout.length===0&&!a.machine.done)run(a,'op');
  run(a,'boundary');const before=a.observe();assert.equal(before.stdout,'a');
  const b=await ExecutionSession.restore(metadata,imageText,await a.save());assert.equal(b.observe().stdout,'a');assert.equal(b.machine.input.position,a.machine.input.position);
  run(a);run(b);assert.equal(b.observe().stdout,'ab');assert.deepEqual(b.machine.result(),a.machine.result());
});
