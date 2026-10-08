import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {parserTables} from '../../tools/bank/parser-tables.mjs';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
import {word} from '../bank-b4/fixture.mjs';
import {loadBankImage} from '../../build/bank/tools.mjs';
const image=JSON.parse(fs.readFileSync(process.env.BANK_IMAGE_PATH??'build/bank/runtime/image.json','utf8'));
const generated=parserTables(image.parserTables.firstPage);
for(const [name,values] of Object.entries(generated.arrays))test(`Z80 reads every signed16 Bison ${name} entry and restores window4`,()=>{
 const f=kernelFixture(`LD IX,0x1234\nLD IY,0xABCD\nLD HL,0\nLD (0xE800),HL\nnext_entry:\nLD HL,(0xE800)\nCALL table32_${name}\nJP C,failed\nLD A,L\nOUT (0xF0),A\nLD A,H\nOUT (0xF0),A\nLD HL,(0xE800)\nINC HL\nLD (0xE800),HL\nLD DE,${values.length}\nOR A\nSBC HL,DE\nJR NZ,next_entry\nLD (0xE804),IX\nLD (0xE806),IY\nXOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A\nHALT`);
 f.machine.run();assert.equal(f.machine.exitCode,0,JSON.stringify(f.machine.result()));assert.deepEqual(f.machine.stdout,values.flatMap(v=>[v&255,(v>>>8)&255]));assert.equal(f.memory.mapping[4],4);assert.equal(word(f.memory,0xE804),0x1234);assert.equal(word(f.memory,0xE806),0xabcd);
});
for(const name of Object.keys(generated.arrays))test(`Bison ${name} lookup rejects its first out-of-range and upper u16 index`,()=>{
 const f=kernelFixture(`LD HL,${generated.arrays[name].length}\nCALL table32_${name}\nOUT (0xF0),A\nLD HL,65535\nCALL table32_${name}\nOUT (0xF0),A\nXOR A\nOUT (0xF2),A\nHALT`);f.machine.run();assert.equal(f.machine.exitCode,0);assert.deepEqual(f.machine.stdout,[3,3]);assert.equal(f.memory.mapping[4],4);
});
test('raw table metadata and image pages preserve all Bison values without byte-sized state limits',()=>{
 assert.deepEqual(image.parserTables,generated.metadata);for(const p of generated.pages)assert.deepEqual(image.pages.find(x=>x.id===p.id),p);assert.ok(generated.arrays.yytable.some(v=>v>254));assert.ok(generated.arrays.yypact.some(v=>v< -255));
 assert.throws(()=>parserTables(0xffff),/overflow/);assert.throws(()=>parserTables(1),/Invalid/);
 const source=fs.readFileSync('build/bank/parser/parser.c','utf8'),report=JSON.parse(fs.readFileSync('build/bank/parser/parser-report.json','utf8'));
 assert.throws(()=>parserTables(0x8022,{source,report:{...report,generator:'unreviewed'}}),/version/);
 assert.throws(()=>parserTables(0x8022,{source,report:{...report,arrays:{...report.arrays,yypact:1}}}),/does not fit/);
});

test('data page placements reject overlap, missing pages, invalid widths and unknown kinds',()=>{
 for(const change of [p=>{p.pageCount=0},p=>{p.bytes=4096},p=>{p.origin=0x2000},p=>{p.firstPage=0x8000},p=>{p.kind='unknown'}]){
  const bad=structuredClone(image);change(bad.placements.at(-1));assert.throws(()=>loadBankImage(bad),/placement|section/);
 }
 const missing=structuredClone(image);missing.pages.pop();assert.throws(()=>loadBankImage(missing),/Incomplete/);
});
