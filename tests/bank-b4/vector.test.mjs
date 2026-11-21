import test from 'node:test';
import assert from 'node:assert/strict';
import {allocatorFixture,word} from './fixture.mjs';
const options={pages:128,maxTstates:100_000_000,extraIncludes:['record.inc','vector.inc']};
const init=pages=>`LD HL,${pages}\nCALL mm_init\nCALL mm_small_init\nCALL buf_init\nCALL vec_init`;
const set=(name,n)=>`LD HL,${n%65536}\nLD (${name}),HL\nLD HL,${Math.floor(n/65536)}\nLD (${name}+2),HL`;
const load=`LD HL,(0xE800)\nLD DE,(0xE802)`;
const create=width=>`LD BC,${width}\nCALL vec_new\nJP C,failed\nLD (0xE800),HL\nLD (0xE802),DE`;
const fail=`HALT\nfailed:\nOUT (0xF2),A`;
test('prepared resize remaps the descriptor after window 5 is used for another page',()=>{
  const f=allocatorFixture(`${init(128)}
${create(4)}
${set('VC_COUNT',1)}
${load}
CALL vec_resize
JP C,failed
LD HL,6
CALL mm_map5
LD HL,(VC_LOADED_VIEW)
LD (HL),0xA5
${set('VC_COUNT',1100)}
CALL vec_resize_loaded
JP C,failed
LD HL,(VC_LOADED_VIEW)
LD A,(HL)
OUT (0xF0),A
${set('VC_INDEX',1099)}
${set('VC_ITEM',0x12345678)}
CALL vec_write_loaded
JP C,failed
${load}
CALL vec_length
JP C,failed
LD (0xE810),HL
${load}
CALL vec_read
JP C,failed
LD HL,VC_ITEM
LD DE,0xE812
LD BC,4
LDIR
${load}
CALL vec_delete
JP C,failed
XOR A
OUT (0xF2),A
${fail}`,options);
  f.machine.run();
  assert.equal(f.machine.exitCode,0,f.machine.fault);
  assert.deepEqual(f.machine.stdout,[0xA5]);
  assert.equal(f.memory.mapping[5],6);
  assert.equal(word(f.memory,0xE810),1100);
  assert.equal(word(f.memory,0xE812),0x5678);
  assert.equal(word(f.memory,0xE814),0x1234);
  assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);
});
for(const width of [1,2,4,8,16,32,64])test(`vector width ${width} grows, preserves elements, clears truncated tail and releases every page`,()=>{
  const count=Math.floor(4096/width)+3;
  const f=allocatorFixture(`${init(128)}\n${create(width)}
${set('VC_COUNT',1)}\n${load}\nCALL vec_resize\nJP C,failed
${set('VC_INDEX',0)}\n${load}\nCALL vec_get\nJP C,failed\nLD (HL),0x69
${set('VC_COUNT',count)}\n${load}\nCALL vec_resize\nJP C,failed
${load}\nCALL vec_get\nJP C,failed\nLD A,(HL)\nOUT (0xF0),A
${set('VC_INDEX',count-1)}\n${load}\nCALL vec_get\nJP C,failed\nLD A,(HL)\nOUT (0xF0),A\nLD (HL),0x45
${set('VC_COUNT',1)}\n${load}\nCALL vec_resize\nJP C,failed
${set('VC_COUNT',count)}\n${load}\nCALL vec_resize\nJP C,failed
${load}\nCALL vec_read\nJP C,failed\nLD A,(VC_ITEM)\nOUT (0xF0),A
${load}\nCALL vec_length\nJP C,failed\nLD (0xE810),HL\nLD (0xE812),DE
${load}\nCALL vec_delete\nJP C,failed
XOR A\nOUT (0xF2),A\n${fail}`,options);
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.deepEqual(f.machine.stdout,[0x69,0,0]);
  assert.equal(word(f.memory,0xE810)+word(f.memory,0xE812)*65536,count);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);
  assert.equal(word(f.memory,f.symbols.VC_NAMESPACE+8),0);assert.equal(word(f.memory,f.symbols.BF_NAMESPACE+8),0);assert.equal(f.memory.mapping[5],5);
});

for(const count of [65535,65536,65537])test(`vector element index ${count-1} keeps its high word`,()=>{
  const f=allocatorFixture(`${init(128)}\n${create(1)}
${set('VC_COUNT',count)}\n${load}\nCALL vec_resize\nJP C,failed
${set('VC_INDEX',count-1)}\nLD A,0x57\nLD (VC_ITEM),A\n${load}\nCALL vec_write\nJP C,failed
XOR A\nLD (VC_ITEM),A\n${load}\nCALL vec_read\nJP C,failed\nLD A,(VC_ITEM)\nOUT (0xF0),A
${set('VC_INDEX',0)}\n${load}\nCALL vec_read\nJP C,failed\nLD A,(VC_ITEM)\nOUT (0xF0),A
${set('VC_INDEX',count)}\n${load}\nCALL vec_get\nOUT (0xF0),A
${load}\nCALL vec_delete\nJP C,failed\nXOR A\nOUT (0xF2),A\n${fail}`,options);
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.deepEqual(f.machine.stdout,[0x57,0,3]);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);
});

for(const width of [0,3,5,63,65,256])test(`vector rejects width ${width} without allocating`,()=>{
  const f=allocatorFixture(`${init(128)}\nLD BC,${width}\nCALL vec_new\nOUT (0xF0),A`,options);
  f.machine.run();assert.deepEqual(f.machine.stdout,[3]);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);
});

test('vector growth failure preserves previous capacity, length, contents and owners',()=>{
  const f=allocatorFixture(`${init(32)}\n${create(4)}
${set('VC_COUNT',2)}\n${load}\nCALL vec_resize\nJP C,failed
${set('VC_INDEX',1)}\n${set('VC_ITEM',0x1234abcd)}\n${load}\nCALL vec_write\nJP C,failed
LD HL,(MM_FREE_COUNT)\nLD (0xE810),HL
${set('VC_COUNT',8193)}\n${load}\nCALL vec_resize\nLD (0xE814),A
LD HL,(MM_FREE_COUNT)\nLD (0xE812),HL
${load}\nCALL vec_length\nLD (0xE816),HL\nLD (0xE818),DE
${load}\nCALL vec_read\nJP C,failed\nLD HL,VC_ITEM\nLD DE,0xE820\nLD BC,4\nLDIR
${load}\nCALL vec_delete\nJP C,failed\nXOR A\nOUT (0xF2),A\n${fail}`,{...options,pages:32});
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(f.memory.read(0xE814),1);
  assert.equal(word(f.memory,0xE810),word(f.memory,0xE812));assert.equal(word(f.memory,0xE816),2);assert.equal(word(f.memory,0xE818),0);
  assert.deepEqual([...f.memory.peekCpu(0xE820,4)],[0xcd,0xab,0x34,0x12]);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),15);
});

for(const [width,count] of [[64,0x04000000],[4,0x40000000],[1,0xffffffff]])test(`vector capacity ${count} width ${width} cannot wrap`,()=>{
  const f=allocatorFixture(`${init(128)}\n${create(width)}\n${set('VC_COUNT',count)}\n${load}\nCALL vec_resize\nOUT (0xF0),A
${load}\nCALL vec_length\nLD (0xE810),HL\nLD (0xE812),DE
${load}\nCALL vec_delete\nJP C,failed\nXOR A\nOUT (0xF2),A\n${fail}`,options);
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.deepEqual(f.machine.stdout,[8]);assert.equal(word(f.memory,0xE810),0);assert.equal(word(f.memory,0xE812),0);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);
});
