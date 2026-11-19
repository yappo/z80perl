import test from 'node:test';import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,mutateSnapshot} from '../bank-b6/fixture.mjs';
import {assembleSource} from '../../build/bank/tools.mjs';
test('M59 clock I/O consumes once per byte and resumes a partial capture',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source('print time;')]);const m=a.machine;
 let reads=0;m.clock.now=()=>{reads++;return 0x0102030405;};
 const asm=assembleSource('ORG 0xE800\nDI\nLD A,1\nOUT (0xB0),A\nLD B,8\nagain: IN A,(0xB1)\nOUT (0xF0),A\nDJNZ again\nXOR A\nOUT (0xF2),A\nHALT');
 for(const r of asm.listing)m.memory.load(14,r.address&4095,Uint8Array.from(r.bytes));
 const c=m.cpu.getState();c.registers.pc=0xE800;m.cpu.loadState(c);m.pins=m.cpu.getPinsOut();
 while(m.clock.cursor!==3||m.cpu.getState().queueDepth)m.advance(1);
 a.status='paused';assert.equal(reads,1);const saved=await a.save(),b=await ExecutionSession.restore(metadata,imageText,saved);
 b.machine.clock.now=()=>{throw Error('Restoring must not recapture');};run(a);run(b);
 assert.equal(a.status,'normal');assert.deepEqual(m.stdout,[5,4,3,2,1,0,0,0]);assert.deepEqual(b.machine.stdout,m.stdout);assert.equal(b.machine.cpu.getState().tstates,m.cpu.getState().tstates);assert.equal(reads,1);
 for(const f of [p=>delete p.machine.clock,p=>p.machine.clock.cursor=10,p=>p.machine.version=4])await assert.rejects(ExecutionSession.restore(metadata,imageText,await mutateSnapshot(saved,f)));
});
