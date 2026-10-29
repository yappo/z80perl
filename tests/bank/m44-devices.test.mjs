import test from 'node:test';
import assert from 'node:assert/strict';
import {assembleSource,PerlComputer,StorageDevice,StandardInput,ByteInput} from '../../build/bank/tools.mjs';
const end='XOR A\nOUT (0xF2),A\nHALT';
function machine(code,options={}){
  const m=new PerlComputer({maxTstates:10_000_000,traceLimit:100,...options});
  for(const r of assembleSource(`ORG 0\nDI\nLD SP,0xFFFE\n${code}\n${end}`).listing)for(let i=0;i<r.bytes.length;i++){
    const p=m.memory.locate(r.address+i);m.memory.load(p.page,p.offset,Uint8Array.of(r.bytes[i]));
  }return m;
}
const setAddress=n=>[0,1,2,3].map(i=>`LD A,${Math.floor(n/2**(i*8))&255}\nOUT (${0xa0+i}),A`).join('\n');
const pattern=n=>Uint8Array.from({length:n},(_,i)=>(i*31+(i>>>8))&255);
const view=m=>({cpu:m.cpu.getState(),storage:m.storage.snapshot(),stdin:m.stdin.snapshot(),input:m.input.snapshot(),memory:m.memory.snapshot(),stdout:m.stdout,exit:m.exitCode,writes:m.memoryWrites,reads:m.ioReads});

test('storage and execution input have independent ports and exactly one side effect per transaction',()=>{
  const code=`IN A,(0xE0)\nOUT (0xF0),A\nIN A,(0xE2)\nOUT (0xF0),A\nIN A,(0xE2)\nOUT (0xF0),A\nIN A,(0xE3)\nOUT (0xF0),A\n${setAddress(0)}\nIN A,(0xA4)\nOUT (0xF0),A\nLD A,42\nOUT (0xA4),A`;
  const options=()=>({input:new ByteInput(Uint8Array.of(7,8)),stdin:new StandardInput(Uint8Array.of(0,255)),storage:new StorageDevice(Uint8Array.of(9,10))});
  const a=machine(code,options()),b=machine(code,options());a.run();
  while(!b.done){b.advance(1);b.observe();b.observe();}
  assert.deepEqual(view(b),view(a));assert.equal(a.termination,'normal');
  assert.deepEqual(a.stdout,[7,0,255,2,9]);assert.deepEqual([...a.storage.bytes],[9,42]);assert.equal(a.input.position,1);
});

test('partial address, completed reads/writes and error latches survive every instruction boundary',()=>{
  const code=`LD A,255\nOUT (0xA0),A\nXOR A\nOUT (0xA0),A\nLD A,1\nOUT (0xA1),A\nIN A,(0xA4)\nOUT (0xF0),A\nIN A,(0xE2)\nOUT (0xF0),A\nLD A,23\nOUT (0xA4),A\nLD A,255\nOUT (0xA3),A\nIN A,(0xA4)\nIN A,(0xA6)\nOUT (0xF0),A`;
  const m=machine(code,{storage:new StorageDevice(pattern(300)),stdin:new StandardInput(Uint8Array.of(45))}),saves=[];
  let last=-1;
  while(!m.done){const c=m.cpu.getState();if(!c.queueDepth&&!c.halted&&m.exitCode===null&&c.tstates!==last){saves.push(m.snapshot());last=c.tstates;}m.advance(1);}
  assert(saves.some(s=>s.storage.address===256));assert(saves.some(s=>s.storage.error===1));assert(saves.some(s=>s.stdin.position===1));
  for(const saved of saves){const r=PerlComputer.restore(saved);r.run();assert.deepEqual(view(r),view(m));}
});

for(const n of [4097,65537])test(`INIR/OTIR crosses bank windows and 16-bit storage offsets for ${n} bytes`,()=>{
  let read='',write='';
  for(let at=0;at<n;at+=4096){
    const count=Math.min(4096,n-at),blocks=count>>>8,tail=count&255;
    const transfer=op=>`LD A,${32+(at>>>12)}\nOUT (0x8C),A\nLD HL,0x6000\nLD C,0xA4\n`+(blocks?`LD D,${blocks}\n${op}_${at}: LD B,0\n${op}\nDEC D\nJR NZ,${op}_${at}\n`:'')+(tail?`LD B,${tail}\n${op}\n`:'');
    read+=transfer('INIR');write+=transfer('OTIR');
  }
  const start=65500,bytes=new Uint8Array(start+n),payload=pattern(n);bytes.set(payload,start);
  const m=machine(setAddress(start)+'\n'+read+setAddress(0)+'\n'+write,{storage:new StorageDevice(bytes)});m.run();
  assert.equal(m.termination,'normal',m.fault);assert.deepEqual(m.storage.bytes.slice(0,n),payload);assert.equal(m.storage.address,n);assert.equal(m.ioReads,n);
  assert.equal(m.io.filter(e=>e.port>=0xa0&&e.port<=0xa3).length,8); // Four address writes before each transfer.
});

test('readonly, range and real FF data differ; reset preserves changed medium',()=>{
  const s=new StorageDevice(Uint8Array.of(255),{readOnly:true});
  assert.equal(s.input(0xa4),255);assert.equal(s.error,0);assert.equal(s.address,1);
  s.output(0xa4,7);assert.equal(s.error,1);assert.equal(s.address,1);s.output(0xa0,0);s.output(0xa4,7);assert.equal(s.error,2);
  assert.equal(s.input(0xa4),255);assert.equal(s.error,2);s.output(0xa6,0);assert.equal(s.error,0);
  const m=machine('LD A,42\nOUT (0xA4),A\nIN A,(0xE2)',{storage:new StorageDevice(Uint8Array.of(0)),stdin:new StandardInput(Uint8Array.of(8))});
  m.run();m.reset();assert.equal(m.storage.address,0);assert.equal(m.storage.bytes[0],42);assert.equal(m.stdin.position,0);
});

test('input distinguishes no pending byte from closed EOF and validates snapshots',()=>{
  const pending=new StandardInput(new Uint8Array(),{closed:false});assert.equal(pending.input(0xe3),0);assert.equal(new StandardInput().input(0xe3),2);
  for(const change of [s=>s.closed=undefined,s=>s.position=-1,s=>s.bytes=[],s=>s.version=2]){const saved=pending.snapshot();change(saved);assert.throws(()=>StandardInput.restore(saved));}
  const storage=new StorageDevice(Uint8Array.of(0));
  for(const change of [s=>s.readOnly=undefined,s=>s.address=0x100000000,s=>s.error=3,s=>s.bytes=[]]){const saved=storage.snapshot();change(saved);assert.throws(()=>StorageDevice.restore(saved));}
});
