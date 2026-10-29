import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
import {StorageDevice,PerlComputer} from '../../build/bank/tools.mjs';
import {formatMedia,inspectMedia,DATA} from '../../tools/m45/media.mjs';
const bytes=s=>Buffer.from(s),pattern=n=>Uint8Array.from({length:n},(_,i)=>(i*19+(i>>>8))&255);
const finish='XOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A\nHALT';
const open=(name,flags=1,handle=0xe800)=>`LD IX,${handle}\nLD HL,0xC000\nLD BC,${Buffer.byteLength(name)}\nLD A,${flags}\nCALL fs45_open\nJP C,failed\n`;
function fixture(body,{files=[],medium,readOnly=false,path='file',data,maxTstates=50_000_000}={}){
 const storage=new StorageDevice(medium??formatMedia(files),{readOnly});
 const f=kernelFixture(body+'\n'+finish,{storage,maxTstates});
 f.memory.load(12,0,bytes(path));if(data)f.memory.load(6,0,data);return f;
}
const result=f=>{f.machine.run();assert.equal(f.machine.termination,'normal',JSON.stringify(f.machine.result()));return f;};

test('Z80 resolves nested paths, dot and parent, and reads binary bytes with independent positions',()=>{
 const content=Uint8Array.of(0,255,65,66),path='/lib/./parts/../file';
 const f=result(fixture(open(path)+`LD HL,0x6000\nLD BC,2\nCALL fs45_read\nJP C,failed\n`+open(path,1,0xe820)+`LD HL,0x6002\nLD BC,4\nCALL fs45_read\nJP C,failed`,{path,files:[{name:'lib/file',bytes:content}],medium:formatMedia([{name:'lib/file',bytes:content}],{directories:['lib/parts']})}));
 assert.deepEqual(f.memory.peekCpu(0x6000,6),Uint8Array.of(0,255,0,255,65,66));assert.equal(f.memory.read(0xe804),2);assert.equal(f.memory.read(0xe824),4);assert.equal(inspectMedia(f.machine.storage.bytes).files.length,1);
});

test('Z80 creates, grows, seeks, overwrites and appends without moving other files',()=>{
 const f=result(fixture(open('file',7)+`LD HL,0x6000\nLD BC,600\nCALL fs45_write\nJP C,failed\nLD HL,1\nLD DE,0\nCALL fs45_seek\nJP C,failed\nLD HL,0x6000\nLD BC,1\nCALL fs45_write\nJP C,failed\nCALL fs45_close\nJP C,failed\n`+open('file',19)+`LD HL,0\nLD DE,0\nCALL fs45_seek\nLD HL,0x6000\nLD BC,1\nCALL fs45_write\nJP C,failed`,{data:pattern(600),files:[{name:'other',bytes:bytes('kept')}]}));
 const media=inspectMedia(f.machine.storage.bytes),wanted=pattern(601);wanted[1]=0;wanted[600]=0;assert.deepEqual(media.files.find(f=>f.name==='file').bytes,wanted);assert.equal(Buffer.from(media.files.find(f=>f.name==='other').bytes).toString(),'kept');
});

test('truncate invalidates another open description cache while retaining its position',()=>{
 const f=result(fixture(open('file',3)+`LD HL,0x6000\nLD BC,2\nCALL fs45_read\nJP C,failed\n`+open('file',11,0xe820)+`LD HL,0x6002\nLD BC,1\nCALL fs45_write\nJP C,failed\nLD IX,0xE800\nLD HL,0x6003\nLD BC,1\nCALL fs45_write\nJP C,failed`,{data:bytes('xxAB'),files:[{name:'file',bytes:pattern(1100)}]}));
 assert.deepEqual(inspectMedia(f.machine.storage.bytes).files[0].bytes,Uint8Array.from(bytes('A\0B')));assert.equal(f.memory.read(0xe804),3);assert.equal(f.memory.read(0xe824),1);
});

test('gap filling and fragmented data chains preserve all bytes',()=>{
 const medium=formatMedia([{name:'file',bytes:bytes('a')},{name:'other',bytes:pattern(1000)}]);
 const f=result(fixture(open('file',3)+`LD HL,1100\nLD DE,0\nCALL fs45_seek\nLD HL,0x6000\nLD BC,2\nCALL fs45_write\nJP C,failed`,{medium,data:bytes('bc')}));
 const contents=inspectMedia(f.machine.storage.bytes).files,actual=contents.find(f=>f.name==='file').bytes,want=new Uint8Array(1102);want[0]=97;want.set(bytes('bc'),1100);assert.deepEqual(actual,want);assert.deepEqual(contents.find(f=>f.name==='other').bytes,pattern(1000));
});

test('Z80 mkdir creates a directory reachable by a subsequent open',()=>{
 const body=`LD HL,0xC000\nLD BC,3\nCALL fs45_mkdir\nJP C,failed\nLD IX,0xE800\nLD HL,0xC004\nLD BC,8\nLD A,7\nCALL fs45_open\nJP C,failed`;
 const f=result(fixture(body,{path:'dir\0dir/file'}));assert.deepEqual(inspectMedia(f.machine.storage.bytes).directories,['','dir']);
});

for(const [path,files,want,flags,ro] of [
 ['missing',[],2,1,false],['file/x',[{name:'file',bytes:bytes('x')}],20,1,false],['lib',[],21,1,false],['a\0b',[],22,7,false],['x'.repeat(256),[],63,7,false],['file',[],30,7,true],
])test('open error '+JSON.stringify(path.slice(0,20))+' returns errno '+want,()=>{
 const medium=formatMedia(files,{directories:['lib']}),f=fixture(open(path,flags),{path,medium,readOnly:ro});f.machine.run();assert.equal(f.machine.exitCode,want);assert.deepEqual(f.machine.storage.bytes,medium);
});

test('writes beyond 64 KiB use 32-bit positions and survive a mid-transfer machine snapshot',()=>{
 const n=65537,payload=pattern(n),body=open('file',7)+Array.from({length:17},(_,i)=>`LD A,${32+i}\nOUT (0x8C),A\nLD HL,0x6000\nLD BC,${Math.min(4096,n-i*4096)}\nCALL fs45_write\nJP C,failed`).join('\n');
 const f=fixture(body,{maxTstates:30_000_000});for(let i=0;i<17;i++)f.memory.load(32+i,0,payload.subarray(i*4096,(i+1)*4096));
 let saved;while(!f.machine.done){f.machine.advance(103);if(!saved&&f.machine.storage.address>65000&&f.machine.storage.address<67000){while(f.machine.cpu.getState().queueDepth)f.machine.advance(1);if(!f.machine.done)saved=f.machine.snapshot();}}
 assert(saved);assert.equal(f.machine.termination,'normal');const restored=PerlComputer.restore(saved);restored.run();assert.deepEqual(restored.result(),f.machine.result());assert.deepEqual(restored.storage.bytes,f.machine.storage.bytes);assert.deepEqual(inspectMedia(restored.storage.bytes).files[0].bytes,payload);
 const read=fixture(open('file')+Array.from({length:17},(_,i)=>`LD A,${32+i}\nOUT (0x8C),A\nLD HL,0x6000\nLD BC,${Math.min(4096,n-i*4096)}\nCALL fs45_read\nJP C,failed`).join('\n')+'\nLD HL,0x6000\nLD BC,1\nCALL fs45_read\nJP C,failed\nLD A,B\nOR C\nJP NZ,failed',{medium:restored.storage.bytes});result(read);
 const got=new Uint8Array(n);for(let i=0;i<17;i++)got.set(read.memory.peekPhysical(32+i,0,Math.min(4096,n-i*4096)),i*4096);assert.deepEqual(got,payload);
 fs.mkdirSync('build/m45',{recursive:true});fs.writeFileSync('build/m45/large.json',JSON.stringify({bytes:n,writeTstates:f.machine.cpu.getState().tstates,readTstates:read.machine.cpu.getState().tstates,snapshotTstates:saved.cpu.tstates,allocatedBlocks:inspectMedia(restored.storage.bytes).total-inspectMedia(restored.storage.bytes).free}));
});

test('capacity failure returns bytes already written and leaves a valid medium',()=>{
 const medium=formatMedia([],{bytes:512*5}),f=fixture(open('file',7)+'LD HL,0x6000\nLD BC,1500\nCALL fs45_write\nLD (0xE840),BC\nJP C,failed',{medium,data:pattern(1500)});f.machine.run();assert.equal(f.machine.exitCode,28);assert.equal(f.memory.read(0xe840)+256*f.memory.read(0xe841),992);assert.deepEqual(inspectMedia(f.machine.storage.bytes).files[0].bytes,pattern(992));
});

test('a truncated file releases blocks for another file and maintains other contents',()=>{
 const medium=formatMedia([{name:'file',bytes:pattern(1100)},{name:'kept',bytes:bytes('keep')}],{bytes:512*10});
 const f=result(fixture(open('file',11),{medium}));const m=inspectMedia(f.machine.storage.bytes);assert.equal(m.files.find(f=>f.name==='file').bytes.length,0);assert.equal(m.free,5);assert.equal(Buffer.from(m.files.find(f=>f.name==='kept').bytes).toString(),'keep');
});

test('invalid file mode operations fail without writes, and seek beyond EOF reads zero bytes',()=>{
 const medium=formatMedia([{name:'file',bytes:bytes('a')}]);
 const f=fixture(open('file')+'LD HL,0x6000\nLD BC,1\nCALL fs45_write\nJP C,failed',{medium});f.machine.run();assert.equal(f.machine.exitCode,9);assert.deepEqual(f.machine.storage.bytes,medium);
 result(fixture(open('file')+'LD HL,65535\nLD DE,65535\nCALL fs45_seek\nLD HL,0x6000\nLD BC,1\nCALL fs45_read\nJP C,failed\nLD A,B\nOR C\nJP NZ,failed',{medium}));
});

test('bad headers, invalid links, data owned by another inode and cycles return EIO',()=>{
 for(const mutate of [
  (m,v)=>m[0]=0,(m,v)=>m[4]=2,(m,v)=>v.setUint32(8,1,true),
  (m,v)=>v.setUint32(512+12,0xffffffff,true),
  (m,v)=>v.setUint32(3*512+8,1,true),
  (m,v)=>v.setUint32(3*512+4,3,true),
 ]){
  const medium=formatMedia([{name:'file',bytes:bytes('ab')}],{bytes:512*8});mutate(medium,new DataView(medium.buffer));
  const f=fixture(open('file',11),{medium,maxTstates:2_000_000});f.machine.run();assert.equal(f.machine.exitCode,5);assert.deepEqual(f.machine.storage.bytes,medium);
 }
});

test('directory sibling cycles are bounded by media capacity',()=>{
 const medium=formatMedia([{name:'other',bytes:bytes('x')}],{bytes:512*8});new DataView(medium.buffer).setUint32(2*512+4,2,true);
 const f=fixture(open('file'),{medium,maxTstates:2_000_000});f.machine.run();assert.equal(f.machine.exitCode,5);assert.deepEqual(f.machine.storage.bytes,medium);
});

test('device inputs preserve offline bytes, and the inspector rejects leaks and duplicate ownership',()=>{
 const m=formatMedia([{name:'a',bytes:bytes('b')}],{bytes:512*6});const original=m.slice();const device=new StorageDevice(m);device.bytes[512]=9;assert.deepEqual(m,original);
 const corrupt=m.slice();new DataView(corrupt.buffer).setUint32(12,0,true);assert.throws(()=>inspectMedia(corrupt),/Unreachable/);
});

for(const mode of [0,8,17,32])test('invalid open mode '+mode+' is rejected',()=>{
 const f=fixture(open('file',mode));f.machine.run();assert.equal(f.machine.exitCode,22);
});

test('caller can supply an allocated workspace page and release it after file operations',()=>{
 const f=result(fixture('LD HL,128\nCALL mm_init\nJP C,failed\nCALL mm_page_alloc\nJP C,failed\nLD (0xE880),HL\nCALL mm_map5\n'+open('file',7)+'LD HL,0x6000\nLD BC,1\nCALL fs45_write\nJP C,failed\nLD HL,5\nCALL mm_map5\nLD HL,(0xE880)\nCALL mm_page_free\nJP C,failed',{data:bytes('x')}));
 assert.equal(inspectMedia(f.machine.storage.bytes).files[0].bytes[0],120);assert.equal(f.memory.read(0xe024)+256*f.memory.read(0xe025),111);
});

test('directory search works beyond 254 inodes and records the linear search cost',()=>{
 const records=[];for(const count of [1,16,256]){
  const files=Array.from({length:count},(_,i)=>({name:'f'+String(i).padStart(3,'0'),bytes:Uint8Array.of(i&255)}));
  const f=result(fixture(open('f000')+'LD HL,0x6000\nLD BC,1\nCALL fs45_read\nJP C,failed',{path:'f000',files,maxTstates:20_000_000}));assert.equal(f.memory.read(0x6000),0);const media=inspectMedia(f.machine.storage.bytes);assert.equal(media.files.length,count);
  records.push({files:count,tstates:f.machine.cpu.getState().tstates,usedBlocks:media.total-media.free,dataBytes:count});
 }fs.mkdirSync('build/m45',{recursive:true});fs.writeFileSync('build/m45/directories.json',JSON.stringify(records,null,2)+'\n');
});

test('workspace RAM exhaustion is distinct from media capacity and does not change the medium',()=>{
 const medium=formatMedia([]);const f=fixture('LD HL,17\nCALL mm_init\nJP C,failed\nCALL mm_page_alloc\nJP C,failed',{medium});f.machine.run();assert.equal(f.machine.exitCode,1);assert.deepEqual(f.machine.storage.bytes,medium);
});

test('mkdir accepts trailing separators but does not invent a missing parent',()=>{
 const f=result(fixture('LD HL,0xC000\nLD BC,6\nCALL fs45_mkdir\nJP C,failed',{path:'dir///'}));assert.deepEqual(inspectMedia(f.machine.storage.bytes).directories,['','dir']);
 const missing=fixture('LD HL,0xC000\nLD BC,7\nCALL fs45_mkdir\nJP C,failed',{path:'dir/new'});missing.machine.run();assert.equal(missing.machine.exitCode,2);
});
