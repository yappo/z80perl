import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {assembleSource,loadBankImage,PerlComputer} from '../../build/bank/tools.mjs';

const image=JSON.parse(fs.readFileSync(process.env.BANK_IMAGE_PATH??'build/bank/runtime/image.json'));
const call=name=>image.kernel.entryPages[name]===0x8000?`CALL ${image.kernel.entries[name]}`:`CALL ${image.symbols.BANK_CALL}\nDW ${image.kernel.entryPages[name]},${image.kernel.entries[name]}`;
for(const pages of [24,256,512])test(`production ROM kernel allocates and returns through the resident bank gate (${pages} RAM pages)`,()=>{
  const memory=loadBankImage(image,{ramPages:pages}),k=image.kernel.symbols;
  const probe=assembleSource(`ORG 0x4000\nDI\nLD SP,0xFFFE\nXOR A\nLD (0xF000),A
LD HL,(${image.bootProfile.cpuAddress+8})\n${call('mm_init')}\nJP C,failed
${call('mm_small_init')}\n${call('buf_init')}
LD HL,1\nLD DE,1\n${call('buf_new')}\nLD (0xE800),A\nJR C,finished
LD (0xE802),HL\nLD (0xE804),DE\nLD (${k.BF_DST_ID}),HL\nLD (${k.BF_DST_ID+2}),DE
LD HL,0\nLD (${k.BF_DST_POS}),HL\nLD (${k.BF_DST_POS+2}),HL
LD HL,1\nLD (${k.BF_COUNT}),HL\nLD (${k.BF_COUNT+2}),HL
LD A,0x6B\nLD (${k.BF_FILL}),A\n${call('buf_fill')}\nJP C,failed
LD HL,(0xE802)\nLD DE,(0xE804)\n${call('buf_release')}\nJP C,failed
finished:\nXOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A\nHALT`,'runtime/bank/integration-test.asm');
  for(const row of probe.listing)for(let i=0;i<row.bytes.length;i++)memory.load(4,(row.address+i)&4095,Uint8Array.of(row.bytes[i]));
  const initial=memory.mapping,machine=new PerlComputer({memory,entry:0x4000,traceLimit:0,maxTstates:30_000_000}).run();
  assert.equal(machine.exitCode,0,machine.fault);assert.equal(memory.read(0xE800),pages===24?1:0);
  assert.equal(memory.read(k.MM_FREE_COUNT)|memory.read(k.MM_FREE_COUNT+1)<<8,pages-17);
  assert.deepEqual(memory.mapping,initial);assert.equal(memory.read(0xf000),0);assert.equal(machine.cpu.getState().registers.sp,0xfffe);
});

test('managed runtime sections replace the transitional image and fit their ROM pairs',()=>{
  assert.equal(image.abi,40);
  assert.equal(image.kernel.firstPage,0x8002);
  assert.equal(image.pages.length,2+image.kernel.sections.filter(s=>s.firstPage!==0x8000).length*2+image.parserTables.pageCount);
  for(const section of image.kernel.sections)assert.ok(section.bytes<8192);
  for(const [name,entry] of Object.entries(image.kernel.entries)){
    const section=image.kernel.sections.find(s=>s.firstPage===image.kernel.entryPages[name]);
    assert.ok(section);assert.ok(entry>=section.origin&&entry<section.origin+section.bytes);
  }
});
