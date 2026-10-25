import test from 'node:test';
import assert from 'node:assert/strict';
import {locateCode} from '../../tools/shared/bank-observation.mjs';

function fixture(symbols){
  const image={placements:[{section:'runtime',firstPage:0x8002,pageCount:2,origin:0x2000,bytes:32}],kernel:{sections:[{firstPage:0x8002,codeSymbols:symbols}]}};
  const memory={locate:address=>({page:0x8002+(address>>>12),offset:address&4095})};
  return {image,memory};
}
test('code location preserves later labels at equal addresses and section bounds',()=>{
  const {image,memory}=fixture(Object.freeze({BEFORE:0x1fff,END_MARKER:0x2000,ENTRY:0x2000,SECOND:0x2008,OUTSIDE:0x2020}));
  for(const [address,name,displacement] of [[0,'ENTRY',0],[7,'ENTRY',7],[8,'SECOND',0],[31,'SECOND',23],[40,'SECOND',32]]){
    const r=locateCode(image,memory,address);assert.equal(r.symbol,name);assert.equal(r.displacement,displacement);
  }
  assert.equal(locateCode(image,memory,0x3000).symbol,null);
});
test('mutable symbol tables remain observable after edits and replacement',()=>{
  const symbols={ENTRY:0x2000},f=fixture(symbols);
  assert.equal(locateCode(f.image,f.memory,4).symbol,'ENTRY');
  symbols.ADDED=0x2004;assert.equal(locateCode(f.image,f.memory,4).symbol,'ADDED');
  symbols.ADDED=0x2010;assert.equal(locateCode(f.image,f.memory,4).symbol,'ENTRY');
  f.image.kernel.sections[0].codeSymbols=Object.freeze({REPLACED:0x2000});
  assert.equal(locateCode(f.image,f.memory,4).symbol,'REPLACED');
});
test('frozen address indexes still use current section bounds',()=>{
  const f=fixture(Object.freeze({ENTRY:0x2000,SECOND:0x2010}));
  assert.equal(locateCode(f.image,f.memory,20).symbol,'SECOND');
  f.image.placements[0].bytes=8;assert.equal(locateCode(f.image,f.memory,20).symbol,'ENTRY');
  f.image.placements[0].origin=0x2030;assert.equal(locateCode(f.image,f.memory,20).symbol,null);
});
