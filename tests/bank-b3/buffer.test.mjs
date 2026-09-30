import test from 'node:test';
import assert from 'node:assert/strict';
import {allocatorFixture,word} from './helpers.mjs';

const u32=(m,a)=>word(m,a)+word(m,a+2)*65536;
const pair=n=>`LD HL,${n%65536}\nLD DE,${Math.floor(n/65536)}`;
const set=(name,n)=>`${pair(n)}\nLD (${name}),HL\nLD (${name}+2),DE`;
const init=pages=>`LD HL,${pages}\nCALL mm_init\nCALL mm_small_init\nCALL buf_init`;
const fail=`HALT\nfailed:\nOUT (0xF2),A\nHALT`;
const newBuffer=(length,to)=>`${pair(length)}\nCALL buf_new\nJP C,failed\nLD (${to}),HL\nLD (${to}+2),DE`;
const load=id=>`LD HL,(${id})\nLD DE,(${id}+2)`;
const copy4=(a,b)=>`LD HL,${a}\nLD DE,${b}\nLD BC,4\nLDIR`;
function pointer(bytes,offset=0){return {page:bytes[offset]|bytes[offset+1]<<8,offset:bytes[offset+2]|bytes[offset+3]<<8};}
function getDirectory(memory,root,key){
  let p=root;
  for(const shift of [24,16,8,0]){assert.notEqual(p.page,65535);p=pointer(memory.peekPhysical(p.page,p.offset+((key>>>shift)&255)*4,4));}
  return p;
}
function descriptor(f,id){const root=pointer(f.memory.peekCpu(f.symbols.BF_NAMESPACE,4)),p=getDirectory(f.memory,root,id);return f.memory.peekPhysical(p.page,p.offset,32);}
function bytes(f,id){
  const d=descriptor(f,id),v=new DataView(d.buffer,d.byteOffset,d.byteLength),length=v.getUint32(4,true),out=new Uint8Array(length),root=pointer(d,12);
  if(d[20]&1)return f.memory.peekPhysical(root.page,root.offset,length);
  for(let i=0;i<length;i+=4096){const p=getDirectory(f.memory,root,i>>>12);out.set(f.memory.peekPhysical(p.page,0,Math.min(4096,length-i)),i);}
  return out;
}
const stopAt=(f,label)=>{
  f.machine.advance(100_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols[label]);
  assert.equal(f.machine.done,false,JSON.stringify(f.machine.result()));
};

for(const length of [0,1,4095,4096,4097,65535,65536,65537])test(`buffer length ${length}: allocate, fill, retain and reclaim`,()=>{
  const f=allocatorFixture(`${init(96)}\n${newBuffer(length,'0xE800')}
${copy4('0xE800','BF_DST_ID')}\n${set('BF_DST_POS',0)}\n${set('BF_COUNT',length)}\nLD A,0x5A\nLD (BF_FILL),A\nCALL buf_fill\nJP C,failed
${load('0xE800')}\nCALL buf_retain\nJP C,failed
live:\nNOP
${load('0xE800')}\nCALL buf_release\nJP C,failed
held:\nNOP
${load('0xE800')}\nCALL buf_release\nJP C,failed
${load('0xE800')}\nCALL buf_release\nLD (0xE810),A
XOR A\nOUT (0xF2),A\n${fail}`,{pages:96,maxTstates:100_000_000});
  stopAt(f,'LIVE');const id=u32(f.memory,0xE800),d=descriptor(f,id);
  assert.equal(new DataView(d.buffer).getUint32(0,true),2);
  assert.equal(new DataView(d.buffer).getUint32(8,true),length>0&&length<=1024?2**Math.ceil(Math.log2(Math.max(length,16))):Math.ceil(length/4096)*4096);
  assert.ok(bytes(f,id).every(b=>b===0x5a));assert.deepEqual(f.memory.mapping.slice(5,8),[5,6,7]);
  stopAt(f,'HELD');assert.equal(descriptor(f,id)[0],1);assert.equal(bytes(f,id).length,length);
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(f.memory.read(0xE810),5);
  assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),79);assert.equal(word(f.memory,f.symbols.BF_NAMESPACE),65535);
  assert.equal(u32(f.memory,f.symbols.BF_NAMESPACE+8),0);assert.deepEqual(f.memory.mapping.slice(5,8),[5,6,7]);
});

for(const pages of [18,19,20,21,22,23,24,25,26,28,32])test(`buffer failure or success with ${pages} RAM pages leaves no allocation leak`,()=>{
  const f=allocatorFixture(`${init(pages)}\n${pair(8193)}\nCALL buf_new\nLD (0xE800),A\nJR C,done
CALL buf_release\nJP C,failed
done:\nXOR A\nOUT (0xF2),A\n${fail}`,{pages});
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(f.memory.read(0xE800),pages<24?1:0);
  assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),pages-17);assert.equal(word(f.memory,f.symbols.BF_NAMESPACE),65535);
  assert.equal(u32(f.memory,f.symbols.BF_NAMESPACE+8),0);assert.deepEqual(f.memory.mapping.slice(5,8),[5,6,7]);
});

for(const length of [0xffffffff,0xfffff001,0x80000000,0x08000001])test(`oversize buffer ${length} does not wrap into a small allocation`,()=>{
  const f=allocatorFixture(`${init(32)}\n${pair(length)}\nCALL buf_new\nOUT (0xF0),A`,{pages:32});
  f.machine.run();assert.deepEqual(f.machine.stdout,[length>0xfffff000?8:1]);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),15);
});

// Z80 fills a nonuniform byte pattern across the whole live buffer. It calls
// the public page resolver once per data page, then uses ordinary LD/INC.
function pattern(id,length){return `${set('BF_POS',0)}\n${set('0xE820',length)}
pattern_page:\n${load(id)}\nCALL buf_page\nJP C,failed
LD A,L\nOUT (0x8C),A\nLD A,H\nOUT (0x8D),A
LD BC,4096\nLD HL,(0xE822)\nLD A,H\nOR L\nJR NZ,pattern_full
LD HL,(0xE820)\nOR A\nSBC HL,BC\nJR NC,pattern_full\nLD BC,(0xE820)
pattern_full:\nPUSH BC\nLD HL,0x6000\nXOR A
pattern_byte:\nLD (HL),A\nINC A\nINC HL\nDEC BC\nPUSH AF\nLD A,B\nOR C\nJR Z,pattern_page_done\nPOP AF\nJR pattern_byte
pattern_page_done:\nPOP AF\nPOP BC\nLD HL,(0xE820)\nOR A\nSBC HL,BC\nLD (0xE820),HL
LD HL,(0xE822)\nLD DE,0\nSBC HL,DE\nLD (0xE822),HL
LD HL,(BF_POS)\nADD HL,BC\nLD (BF_POS),HL\nJR NC,pattern_pos_ready\nLD HL,(BF_POS+2)\nINC HL\nLD (BF_POS+2),HL
pattern_pos_ready:\nLD HL,(0xE820)\nLD DE,(0xE822)\nLD A,H\nOR L\nOR D\nOR E\nJP NZ,pattern_page
LD A,6\nOUT (0x8C),A\nXOR A\nOUT (0x8D),A`};

for(const [source,dest,count,same] of [[3,4093,4095,false],[4093,3,4096,false],[3,4093,4097,false],[0,0,65537,false],[3,4093,65537,false],[4093,3,65536,false],[0,1,65537,true],[1,0,65537,true],[4093,4110,65535,true],[4110,4093,65535,true],[100,100,4097,true]])test(`memmove ${source} -> ${dest}, ${count} bytes, ${same?'same':'different'} buffer`,()=>{
  const length=73728;
  const f=allocatorFixture(`${init(128)}\n${newBuffer(length,'0xE800')}
${same?copy4('0xE800','0xE804'):newBuffer(length,'0xE804')}
${pattern('0xE800',length)}
${copy4('0xE804','BF_DST_ID')}\n${set('BF_DST_POS',0)}\n${set('BF_COUNT',same?0:length)}\nLD A,0xAA\nLD (BF_FILL),A\nCALL buf_fill\nJP C,failed
${copy4('0xE800','BF_SRC_ID')}\n${copy4('0xE804','BF_DST_ID')}
${set('BF_SRC_POS',source)}\n${set('BF_DST_POS',dest)}\n${set('BF_COUNT',count)}
CALL buf_copy\nJP C,failed\nXOR A\nOUT (0xF2),A\n${fail}`,{pages:128,maxTstates:100_000_000});
  f.machine.run();assert.equal(f.machine.exitCode,0,JSON.stringify(f.machine.result()));
  const expected=Uint8Array.from({length},(_,i)=>same?i&255:0xaa),original=Uint8Array.from({length},(_,i)=>i&255);
  expected.set(original.subarray(source,source+count),dest);
  assert.deepEqual(bytes(f,u32(f.memory,0xE804)),expected);
  if(!same)assert.deepEqual(bytes(f,u32(f.memory,0xE800)),original);
  assert.equal(u32(f.memory,f.symbols.BF_SRC_POS),source);assert.equal(u32(f.memory,f.symbols.BF_DST_POS),dest);
  assert.equal(u32(f.memory,f.symbols.BF_COUNT),count);assert.deepEqual(f.memory.mapping.slice(5,8),[5,6,7]);
});

for(const [pos,count,expected] of [[65535,0,0],[65535,1,3],[65536,0,3],[1,65535,3],[0,65536,3],[0xffffffff,2,3],[2,0xffffffff,3]])test(`range ${pos}+${count} against 65535 is checked without truncation`,()=>{
  const f=allocatorFixture(`${init(64)}\n${newBuffer(65535,'0xE800')}
${copy4('0xE800','BF_DST_ID')}\n${set('BF_DST_POS',0)}\n${set('BF_COUNT',65535)}\nLD A,0x55\nLD (BF_FILL),A\nCALL buf_fill\nJP C,failed
${set('BF_DST_POS',pos)}\n${set('BF_COUNT',count)}\nLD A,0xAA\nLD (BF_FILL),A\nCALL buf_fill\nOUT (0xF0),A\nXOR A\nOUT (0xF2),A\n${fail}`,{pages:64});
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.deepEqual(f.machine.stdout,[expected]);
  assert.ok(bytes(f,u32(f.memory,0xE800)).every(b=>b===0x55));assert.deepEqual(f.memory.mapping.slice(5,8),[5,6,7]);
});

test('allocation failure leaves a live buffer and its namespace entry unchanged',()=>{
  const f=allocatorFixture(`${init(32)}\n${newBuffer(8193,'0xE800')}
${copy4('0xE800','BF_DST_ID')}\n${set('BF_DST_POS',0)}\n${set('BF_COUNT',8193)}\nLD A,0x37\nLD (BF_FILL),A\nCALL buf_fill\nJP C,failed
LD HL,(MM_FREE_COUNT)\nLD (0xE810),HL
${pair(32768)}\nCALL buf_new\nLD (0xE812),A
LD HL,(MM_FREE_COUNT)\nLD (0xE814),HL
live_oom:\nNOP
${load('0xE800')}\nCALL buf_release\nJP C,failed\nXOR A\nOUT (0xF2),A\n${fail}`,{pages:32});
  stopAt(f,'LIVE_OOM');assert.equal(f.memory.read(0xE812),1);assert.equal(word(f.memory,0xE810),word(f.memory,0xE814));
  assert.ok(bytes(f,u32(f.memory,0xE800)).every(b=>b===0x37));assert.equal(u32(f.memory,f.symbols.BF_NAMESPACE+8),1);
  f.machine.run();assert.equal(f.machine.exitCode,0);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),15);
});

test('buffer refcount crosses 65535 and rejects 32-bit overflow before changing ownership',()=>{
  const f=allocatorFixture(`${init(32)}\n${newBuffer(1,'0xE800')}
LD IX,BF_NAMESPACE\n${load('0xE800')}\nCALL id_get\nJP C,failed
CALL mm_map5\nLD HL,0x5000\nADD HL,DE\nLD (HL),255\nINC HL\nLD (HL),255\nINC HL\nLD (HL),0\nINC HL\nLD (HL),0
LD HL,5\nCALL mm_map5
${load('0xE800')}\nCALL buf_retain\nJP C,failed
high_ref:\nNOP
${load('0xE800')}\nCALL buf_release\nJP C,failed
borrow_ref:\nNOP
LD IX,BF_NAMESPACE\n${load('0xE800')}\nCALL id_get\nJP C,failed
CALL mm_map5\nLD HL,0x5000\nADD HL,DE\nLD (HL),255\nINC HL\nLD (HL),255\nINC HL\nLD (HL),255\nINC HL\nLD (HL),255
LD HL,5\nCALL mm_map5
${load('0xE800')}\nCALL buf_retain\nLD (0xE810),A
XOR A\nOUT (0xF2),A\n${fail}`,{pages:32});
  stopAt(f,'HIGH_REF');const id=u32(f.memory,0xE800);assert.equal(new DataView(descriptor(f,id).buffer).getUint32(0,true),65536);
  stopAt(f,'BORROW_REF');assert.equal(new DataView(descriptor(f,id).buffer).getUint32(0,true),65535);
  f.machine.run();assert.equal(f.machine.exitCode,0);assert.equal(f.memory.read(0xE810),8);
  assert.equal(new DataView(descriptor(f,id).buffer).getUint32(0,true),0xffffffff);
});

test('a 32-bit buffer uses physical pages above 255 with the same software API',()=>{
  const f=allocatorFixture(`${init(512)}\nLD BC,240
reserve:\nPUSH BC\nCALL mm_page_alloc\nJP C,failed\nPOP BC\nDEC BC\nLD A,B\nOR C\nJR NZ,reserve
${newBuffer(65537,'0xE800')}
${copy4('0xE800','BF_DST_ID')}\n${set('BF_DST_POS',0)}\n${set('BF_COUNT',65537)}\nLD A,0x91\nLD (BF_FILL),A\nCALL buf_fill\nJP C,failed
XOR A\nOUT (0xF2),A\n${fail}`,{pages:512});
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.ok(bytes(f,u32(f.memory,0xE800)).every(b=>b===0x91));
  const d=descriptor(f,u32(f.memory,0xE800)),root=pointer(d,12);assert.ok(getDirectory(f.memory,root,0).page>255);
  assert.ok(getDirectory(f.memory,root,16).page>255);assert.deepEqual(f.memory.mapping.slice(5,8),[5,6,7]);
});

for(const [pos,length] of [[0,0],[4096,4096],[65536,65536],[65537,65537],[0xffffffff,65537]])test(`page resolver rejects position ${pos} for length ${length}`,()=>{
  const f=allocatorFixture(`${init(64)}\n${newBuffer(length,'0xE800')}\n${set('BF_POS',pos)}\n${load('0xE800')}\nCALL buf_page\nOUT (0xF0),A\nXOR A\nOUT (0xF2),A\n${fail}`,{pages:64});
  f.machine.run();assert.equal(f.machine.exitCode,0);assert.deepEqual(f.machine.stdout,[3]);assert.deepEqual(f.memory.mapping.slice(5,8),[5,6,7]);
});

for(const [srcPos,dstPos,count] of [[65535,0,1],[0,65535,1],[0xffffffff,0,2],[0,0,65536],[0,0,0xffffffff]])test(`copy rejects range ${srcPos}/${dstPos}/${count} before writing destination`,()=>{
  const f=allocatorFixture(`${init(96)}\n${newBuffer(65535,'0xE800')}\n${newBuffer(65535,'0xE804')}
${copy4('0xE804','BF_DST_ID')}\n${set('BF_DST_POS',0)}\n${set('BF_COUNT',65535)}\nLD A,0x73\nLD (BF_FILL),A\nCALL buf_fill\nJP C,failed
${copy4('0xE800','BF_SRC_ID')}\n${set('BF_SRC_POS',srcPos)}\n${set('BF_DST_POS',dstPos)}\n${set('BF_COUNT',count)}
CALL buf_copy\nOUT (0xF0),A\nXOR A\nOUT (0xF2),A\n${fail}`,{pages:96});
  f.machine.run();assert.equal(f.machine.exitCode,0);assert.deepEqual(f.machine.stdout,[3]);
  assert.ok(bytes(f,u32(f.memory,0xE804)).every(b=>b===0x73));assert.deepEqual(f.memory.mapping.slice(5,8),[5,6,7]);
});
