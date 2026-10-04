import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
import {MemoryController,standardMemoryProfile,PerlComputer,assembleSource,symbolsOf} from '../../build/bank/tools.mjs';

// Assemble the same Z80 workload against a selected implementation directory.
// Alternative assembly is a measurement input, never a host-side ID resolver.
const directory=path.resolve(process.argv[2]??'runtime/bank');
const output=process.argv[3]??'build/bank/directory-cost.json';
const keys=[0,1,255,256,65535,65536,0x01000000,0x12345678,0x80abcdef,0xffffffff];
const key=k=>`LD HL,${k%65536}\nLD DE,${Math.floor(k/65536)}`;
const check=`JP C,failed\nLD A,H\nOR A\nJP NZ,wrong\nLD A,L\nCP 17\nJP NZ,wrong\nLD A,D\nOR A\nJP NZ,wrong\nLD A,E\nCP 123\nJP NZ,wrong`;
const source=`ORG 0\nJP probe
${['memory-abi','page-allocator','small-allocator','id-directory','buffer'].map(n=>`INCLUDE "${n}.inc"`).join('\n')}
probe:\nDI\nLD SP,65534\nLD HL,128\nCALL mm_init\nCALL mm_small_init
LD IX,0xE800\nCALL id_namespace_init\nCALL mm_page_alloc\nLD (ID_VALUE),HL\nLD HL,123\nLD (ID_VALUE+2),HL
${keys.map(k=>`${key(k)}\nCALL id_dir_put\nJP C,failed`).join('\n')}
LD IY,0x1234\nLD A,1\nOUT (0xF5),A\nLD BC,100
repeat:\nPUSH BC
${keys.map(k=>`${key(k)}\nCALL id_dir_get\n${check}`).join('\n')}
POP BC\nDEC BC\nLD A,B\nOR C\nJP NZ,repeat
LD A,2\nOUT (0xF5),A
${key(0x12345679)}\nCALL id_dir_get\nCP 5\nJP NZ,wrong
${keys.toReversed().map(k=>`${key(k)}\nCALL id_dir_delete\nJP C,failed\n${key(k)}\nCALL id_dir_get\nCP 5\nJP NZ,wrong`).join('\n')}
LD (0xE810),IY\nXOR A\nOUT (0xF2),A\nHALT
wrong:\nLD A,99
failed:\nOUT (0xF2),A\nHALT`;
const image=assembleSource(source,path.join(directory,'probe.asm')),symbols=symbolsOf(image);
const end=Math.max(...image.listing.map(r=>r.address+r.bytes.length));
assert.ok(end<0x4000,'Probe overlaps data windows');
const profile=standardMemoryProfile(128);
for(let page=2;page<Math.ceil(end/4096);page++)profile.reset[page]=0x8000+page;
const memory=new MemoryController(profile);
for(const row of image.listing)for(let i=0;i<row.bytes.length;i++){const at=row.address+i;memory.load(0x8000+(at>>>12),at&4095,Uint8Array.of(row.bytes[i]));}
const m=new PerlComputer({memory,maxTstates:30_000_000,traceLimit:0}).run();
assert.equal(m.exitCode,0,m.fault);assert.deepEqual([...memory.peekCpu(0xE810,2)],[0x34,0x12]);
assert.equal(memory.mapping[5],5);assert.equal(memory.read(symbols.MM_FREE_COUNT),110);
const result={directory:path.relative(process.cwd(),directory),sourceSha256:createHash('sha256').update(fs.readFileSync(path.join(directory,'id-directory.inc'))).digest('hex'),lookups:1000,lookupTstates:m.phases[1].tstates-m.phases[0].tstates,totalTstates:m.cpu.getState().tstates,bankWrites:m.bankWrites,memoryWrites:m.memoryWrites,cpuStack:65534-m.minSp,phases:m.phases};
fs.writeFileSync(output,JSON.stringify(result,null,2)+'\n');console.log(result);
