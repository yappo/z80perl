import assert from 'node:assert/strict';
import fs from 'node:fs';
import {build} from 'esbuild';
import {StoragePrototype} from './storage-prototype.mjs';

await build({entryPoints:['tools/bank/index.mjs'],bundle:true,platform:'node',format:'esm',target:'node22',outfile:'build/m43/bus-tools.mjs'});
const {assembleSource,MemoryController,standardMemoryProfile,PerlComputer}=await import('../../build/m43/bus-tools.mjs');
let inAccumulatorRegisterPort='accepted';
try{assembleSource('ORG 0\nIN A,(C)');}catch(error){inAccumulatorRegisterPort=String(error.message);}

const end='XOR A\nOUT (0xF2),A\nHALT';
const setAddress=n=>[0,1,2,3].map(i=>`LD A,${Math.floor(n/2**(i*8))&255}\nOUT (${0xa0+i}),A`).join('\n');
const pattern=n=>Uint8Array.from({length:n},(_,i)=>(i*17+(i>>>8))&255);
const records=[];
function fixture(body,device){
  const image=assembleSource(`ORG 0\nDI\nLD SP,0xFFFE\n${body}\n${end}`);
  const memory=new MemoryController(standardMemoryProfile());
  for(const row of image.listing)for(let i=0;i<row.bytes.length;i++){
    const p=memory.locate(row.address+i);memory.load(p.page,p.offset,Uint8Array.of(row.bytes[i]));
  }
  let reads=0,writes=0,addresses=0;
  const machine=new PerlComputer({memory,maxTstates:10_000_000,traceLimit:0,
    readIo:port=>{if((port&255)===0xa4)reads++;return device.input(port);},
    observeBus:event=>{if(event.kind!=='io-write')return;if(event.port===0xa4)writes++;if(event.port>=0xa0&&event.port<=0xa3)addresses++;device.output(event.address,event.value);}});
  return {machine,memory,counts:()=>({reads,writes,addressWrites:addresses})};
}
function run(name,body,device,{slice=null}={}){
  const f=fixture(body,device);
  if(slice){while(!f.machine.done){f.machine.advance(slice);f.machine.observe();f.machine.observe();}}else f.machine.run();
  assert.equal(f.machine.termination,'normal',f.machine.fault);
  records.push({name,tstates:f.machine.cpu.getState().tstates,...f.counts()});return f;
}
function transfer(length,direction){
  let source='LD C,0xA4\n',at=0,page=32;
  while(at<length){
    const count=Math.min(4096,length-at),blocks=Math.floor(count/256),tail=count%256;
    source+=`LD A,${page++}\nOUT (0x8C),A\nLD HL,0x6000\n`;
    if(blocks)source+=`LD D,${blocks}\nblock_${at}:\nLD B,0\n${direction}\nDEC D\nJR NZ,block_${at}\n`;
    if(tail)source+=`LD B,${tail}\n${direction}\n`;
    at+=count;
  }
  return source;
}
function ramBytes(memory,n){return Uint8Array.from({length:n},(_,i)=>memory.peekPhysical(32+(i>>>12),i&4095,1)[0]);}

const registers=new StoragePrototype(new Uint8Array(65537));
registers.output(0xa0,255);registers.output(0xa0,0);assert.equal(registers.address,0);
registers.output(0xa1,1);assert.equal(registers.address,256);
registers.output(0xa2,1);assert.equal(registers.address,65792);
const saved=registers.snapshot(),restored=StoragePrototype.restore(saved);assert.equal(restored.address,65792);
assert.equal(restored.input(0xa4),255);assert.equal(restored.input(0xa6),1);assert.equal(restored.address,65792);
restored.output(0xa6,0);assert.equal(restored.input(0xa6),0);saved.bytes[0]=123;assert.equal(restored.bytes[0],0);
registers.reset();assert.equal(registers.address,0);
const ro=new StoragePrototype(Uint8Array.of(255),{readOnly:true});
assert.equal(ro.input(0xa4),255);assert.equal(ro.error,0);assert.equal(ro.address,1);
ro.reset();ro.output(0xa4,12);assert.equal(ro.error,2);assert.equal(ro.address,0);assert.equal(ro.bytes[0],255);
assert.equal(ro.input(0xa4),255);assert.equal(ro.error,2);ro.output(0xa6,0);assert.equal(ro.error,0);

for(const length of [1,255,256,257,4097,65537]){
  const start=65500,bytes=pattern(start+length),d=new StoragePrototype(bytes);
  const f=run(`inir-${length}`,setAddress(start)+'\n'+transfer(length,'INIR'),d);
  assert.deepEqual(ramBytes(f.memory,length),bytes.slice(start));assert.equal(d.address,start+length);
  assert.equal(f.counts().reads,length);assert.equal(f.counts().addressWrites,4);
  const target=new StoragePrototype(new Uint8Array(length)),g=fixture(setAddress(0)+'\n'+transfer(length,'OTIR'),target);
  for(let at=0;at<length;at+=4096)g.memory.load(32+(at>>>12),0,bytes.slice(start+at,start+Math.min(length,at+4096)));
  g.machine.run();assert.equal(g.machine.termination,'normal',g.machine.fault);assert.deepEqual(target.bytes,bytes.slice(start));
  assert.equal(g.counts().writes,length);assert.equal(target.address,length);
  records.push({name:`otir-${length}`,tstates:g.machine.cpu.getState().tstates,...g.counts()});
}

const n=512,bytes=pattern(n);
const bulk=run('bulk-512',setAddress(0)+'\nLD HL,0x6000\nLD C,0xA4\nLD D,2\nblk:\nLD B,0\nINIR\nDEC D\nJR NZ,blk',new StoragePrototype(bytes));
const scalarBody=setAddress(0)+'\nLD HL,0x6000\nLD C,0xA4\nLD D,2\nouter:\nLD B,0\nnext:\nIN E,(C)\nLD (HL),E\nINC HL\nDJNZ next\nDEC D\nJR NZ,outer';
const scalar=run('scalar-512',scalarBody,new StoragePrototype(bytes));
assert.deepEqual(bulk.memory.peekCpu(0x6000,n),bytes);assert.deepEqual(scalar.memory.peekCpu(0x6000,n),bytes);
const body=setAddress(255)+'\nLD HL,0x6000\nLD BC,0x02A4\nINIR\n'+setAddress(0)+'\nLD HL,0x6000\nLD BC,0x02A4\nOTIR';
const directDevice=new StoragePrototype(pattern(300)),slicedDevice=new StoragePrototype(pattern(300));
const direct=run('transactions-full',body,directDevice),sliced=run('transactions-tstate',body,slicedDevice,{slice:1});
assert.deepEqual(slicedDevice.snapshot(),directDevice.snapshot());assert.deepEqual(sliced.counts(),direct.counts());
assert.equal(sliced.machine.cpu.getState().tstates,direct.machine.cpu.getState().tstates);

const result={purpose:'M43 isolated storage design experiment; no Perl file operations',
  prototypeStateChecks:'passed',transactionEquivalence:'passed',
  assemblerInAccumulatorRegisterPort:inAccumulatorRegisterPort,
  machineSnapshot:'not tested: external callbacks are intentionally not snapshot-capable',
  records,transfer512:{bulk:bulk.machine.cpu.getState().tstates,scalar:scalar.machine.cpu.getState().tstates}};
fs.mkdirSync('build/m43',{recursive:true});fs.writeFileSync('build/m43/storage-probe.json',JSON.stringify(result,null,2)+'\n');
console.log(JSON.stringify(result,null,2));
