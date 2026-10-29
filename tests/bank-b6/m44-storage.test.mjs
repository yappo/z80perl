import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {spawnSync} from 'node:child_process';
import {ExecutionSession,imageText,metadata,source,run,mutateSnapshot} from './fixture.mjs';
import {assembleSource} from '../../build/bank/tools.mjs';
const options=()=>({storageBytes:Buffer.from([0,255,33]),stdinBytes:Buffer.from([0,255,44])});
const create=(o=options())=>ExecutionSession.create(metadata,imageText,[source('print 1;')],o);

test('session owns independent bytes, observes without consumption and preserves partial storage updates',async()=>{
 const o=options(),a=await create(o),m=a.machine;
 o.storageBytes[0]=21;o.stdinBytes[0]=22;assert.equal(m.storage.bytes[0],0);assert.equal(m.stdin.bytes[0],0);
 const code=assembleSource('ORG 0xE800\nDI\nLD A,17\nOUT (0xA4),A\nIN A,(0xE2)\nOUT (0xF0),A\nIN A,(0xA4)\nOUT (0xF0),A\nLD A,18\nOUT (0xA4),A\nXOR A\nOUT (0xF2),A\nHALT');
 for(const r of code.listing)m.memory.load(14,r.address&4095,Uint8Array.from(r.bytes));
 const cpu=m.cpu.getState();cpu.registers.pc=0xE800;m.cpu.loadState(cpu);m.pins=m.cpu.getPinsOut();
 while(!m.stdin.position||m.cpu.getState().queueDepth)m.advance(1);a.status='paused';
 const observation=a.observe();for(let i=0;i<3;i++)assert.deepEqual(a.observe(),observation);
 const saved=await a.save(),b=await ExecutionSession.restore(metadata,imageText,saved);
 assert.deepEqual(b.machine.storage.snapshot(),m.storage.snapshot());assert.deepEqual(b.machine.stdin.snapshot(),m.stdin.snapshot());
 run(a);run(b);assert.equal(a.status,'normal');assert.deepEqual(b.machine.result(),m.result());
 assert.deepEqual([...m.storage.bytes],[17,255,18]);assert.deepEqual(b.machine.storage.bytes,m.storage.bytes);
 a.reset();assert.deepEqual([...m.storage.bytes],[17,255,18]);assert.equal(m.stdin.position,0);assert.equal(m.storage.address,0);
});

test('session codec rejects invalid device state instead of silently supplying an empty device',async()=>{
 const a=await create(),saved=await a.save();
 for(const f of [p=>delete p.machine.storage,p=>delete p.machine.stdin,p=>p.machine.storage.bytes='gg',p=>p.machine.storage.address=-1,p=>p.machine.storage.readOnly=null,p=>p.machine.stdin.position=4,p=>p.machine.stdin.closed=0])
  await assert.rejects(ExecutionSession.restore(metadata,imageText,await mutateSnapshot(saved,f)));
});

test('CLI mounts, exports and restores byte media and execution stdin',()=>{
 const dir='build/m44/cli';fs.mkdirSync(dir,{recursive:true});
 const medium=Buffer.from([0,255,17]),input=Buffer.from([255,0,33]);
 fs.writeFileSync(dir+'/media.bin',medium);fs.writeFileSync(dir+'/stdin.bin',input);
 function cli(args){const r=spawnSync(process.execPath,['tools/bank/cli.mjs',...args],{encoding:'utf8',timeout:30000});assert.equal(r.status,0,r.stderr);return r;}
 cli(['-e','print 1;','--storage',dir+'/media.bin','--storage-readonly','--stdin',dir+'/stdin.bin','--boundary','--save',dir+'/save.json','--storage-out',dir+'/export.bin']);
 assert.deepEqual(fs.readFileSync(dir+'/export.bin'),medium);
 cli(['--restore',dir+'/save.json','--boundary','--report',dir+'/report.json','--storage-out',dir+'/resumed.bin']);
 const r=JSON.parse(fs.readFileSync(dir+'/report.json'));assert.equal(r.storage.capacity,3);assert.equal(r.storage.readOnly,true);assert.equal(r.stdin.length,3);
 assert.deepEqual(fs.readFileSync(dir+'/resumed.bin'),medium);
 const payload=JSON.parse(JSON.parse(fs.readFileSync(dir+'/save.json')).data);assert.equal(payload.machine.stdin.bytes,input.toString('hex'));
});
