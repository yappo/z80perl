import {CURRENT_BANK_ABI} from '../shared/bank-image.mjs';
import fs from 'node:fs';
import {assembleSource,symbolsOf,writeArtifacts} from '../../build/bank/tools.mjs';

// Only the gateway, reset path and immutable machine profile are resident.
// The managed runtime is linked separately. No old flat runtime is embedded.
export function linkResident(output='build/bank/runtime',boot={page:0x8002,address:0x2000},romPages=64) {
  if(!Number.isInteger(romPages)||romPages<2||romPages>0x8000)throw Error('Invalid installed ROM size');
  const source=`CPU_STACK_MIN EQU 0xF800\nCPU_STACK_TOP EQU 0xFFFE
BANK_DEPTH EQU 0xF000\nBANK_TARGET_PAGE EQU 0xF002\nBANK_TARGET_ADDR EQU 0xF004
ORG 0\nDI\nLD SP,CPU_STACK_TOP\nXOR A\nLD (BANK_DEPTH),A
LD HL,(BOOT_DESCRIPTOR+8)\nCALL bank_call\nDW ${boot.page},${boot.address}
OUT (0xF2),A\nHALT
${fs.readFileSync('runtime/bank/gateway.inc','utf8')}
BOOT_DESCRIPTOR:\nDW 0x4D42,1,4096,0,256,0x8000,${romPages},16\n`;
  const assembled=assembleSource(source,'runtime/bank/resident.asm'),symbols=symbolsOf(assembled);
  const bytes=Math.max(...assembled.listing.map(r=>r.address+r.bytes.length));
  if(bytes>8192)throw Error('Resident section exceeds its ROM pair');
  const pages=Array.from({length:2},(_,i)=>({id:0x8000+i,bytes:Array(4096).fill(255)}));
  for(const row of assembled.listing)for(let i=0;i<row.bytes.length;i++){const at=row.address+i;pages[at>>>12].bytes[at&4095]=row.bytes[i];}
  fs.mkdirSync(output,{recursive:true});fs.writeFileSync(output+'/resident.asm',source);writeArtifacts(assembled,output+'/resident');
  const address=symbols.BOOT_DESCRIPTOR;
  return {version:1,abi:CURRENT_BANK_ABI,entry:0,bootProfile:{page:0x8000+(address>>>12),offset:address&4095,cpuAddress:address,bytes:16},placements:[{section:'resident',firstPage:0x8000,origin:0,bytes}],symbols,pages};
}
