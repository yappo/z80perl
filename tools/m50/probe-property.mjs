import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import {fileURLToPath} from 'node:url';
import {assembleSource,symbolsOf,MemoryController,standardMemoryProfile,PerlComputer} from '../../build/bank/tools.mjs';
import {properties} from './properties.mjs';
const code=assembleSource('ORG 0\nDI\nLD SP,0xFFFE\nCALL u50_property\nLD (0xE850),A\nXOR A\nOUT (0xF2),A\nHALT\n'+fs.readFileSync('tools/m50/unicode-property.inc','utf8'));
const s=symbolsOf(code);
export function propertyProbe(){
 const data=properties(),rows=[];
 for(const[name,bounds]of Object.entries(data.tables)){
  const bytes=Buffer.alloc(bounds.length*4);bounds.forEach((n,i)=>bytes.writeUInt32LE(Number(n),i*4));
  const samples=new Set([0,32,48,65,95,233,0x301,0x3042,0x4e00,0x1f600,0x20000,0x10ffff,0x110000,0xffffffff]);
  for(const i of [0,1,2,1023,1024,bounds.length-2,bounds.length-1])if(i>=0&&i<bounds.length)for(const d of [-1,0,1]){const n=Number(bounds[i])+d;if(n>=0)samples.add(n);}
  for(const value of samples){
   const memory=new MemoryController(standardMemoryProfile());
   for(const row of code.listing)for(let i=0;i<row.bytes.length;i++){const p=memory.locate(row.address+i);memory.load(p.page,p.offset,Uint8Array.of(row.bytes[i]));}
   for(let i=0;i<bytes.length;i+=4096)memory.load(0x8010+(i>>>12),0,bytes.subarray(i,i+4096));
   for(let i=0;i<4;i++)memory.write(s.U50_PROP_VALUE+i,(value>>>i*8)&255);
   memory.write(s.U50_PROP_PAGE,0x10);memory.write(s.U50_PROP_PAGE+1,0x80);
   memory.write(s.U50_PROP_COUNT,bounds.length&255);memory.write(s.U50_PROP_COUNT+1,bounds.length>>>8);
   const machine=new PerlComputer({memory,maxTstates:50000,traceLimit:0});machine.run();assert.equal(machine.exitCode,0,machine.fault);
   const expected=bounds.filter(n=>n<=value).length%2;assert.equal(memory.read(0xE850),expected,name+' '+value);assert.equal(memory.mapping[13],13);
   rows.push({property:name,value,member:expected,tstates:machine.cpu.getState().tstates});
  }
 }
 return {purpose:'Z80 property-table lookup prototype; no production regex/identifier integration',unicode:data.unicode,tableBytes:Object.values(data.tables).reduce((n,a)=>n+4*a.length,0),codeAndDriverBytes:Math.max(...code.listing.map(r=>r.address+r.bytes.length)),rows};
}
if(process.argv[1]&&path.resolve(process.argv[1])===fileURLToPath(import.meta.url)){const r=propertyProbe();fs.mkdirSync('build/m50',{recursive:true});fs.writeFileSync('build/m50/property-probe.json',JSON.stringify(r,null,2)+'\n');console.log({checks:r.rows.length,tableBytes:r.tableBytes,codeAndDriverBytes:r.codeAndDriverBytes,minTstates:Math.min(...r.rows.map(x=>x.tstates)),maxTstates:Math.max(...r.rows.map(x=>x.tstates))});}
