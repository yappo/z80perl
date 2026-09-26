// Isolated Z80 lookup prototypes, not the language runtime. Construction is excluded.
import fs from 'node:fs';import assert from 'node:assert/strict';
import {assembleSource,symbolsOf,runMachine} from '../../build/m17/tools.mjs';
fs.mkdirSync('docs/development/results/m17',{recursive:true});
const hash=s=>[...Buffer.from(s)].reduce((h,b)=>((h<<1|h>>>7)^b)&255,0)&15;
const compare=`compare:\n PUSH BC\n LD DE,0x9000\n LD B,8\nbytes:\n LD A,(DE)\n CP (HL)\n JP NZ,different\n INC DE\n INC HL\n DJNZ bytes\ndifferent:\n POP BC\n RET\n`;
const routines={linear:` LD IX,0x8000\n LD B,COUNT\nscan:\n LD L,(IX+0)\n LD H,(IX+1)\n CALL compare\n JP Z,found\n LD DE,4\n ADD IX,DE\n DJNZ scan\n XOR A\n RET\nfound:\n LD A,1\n RET\n`,chained:` LD HL,0x9000\n LD B,8\n XOR A\nhash_loop:\n RLCA\n XOR (HL)\n INC HL\n DJNZ hash_loop\n AND 15\n LD L,A\n LD H,0\n ADD HL,HL\n LD DE,0x8800\n ADD HL,DE\n LD E,(HL)\n INC HL\n LD D,(HL)\nscan:\n LD A,D\n OR E\n RET Z\n PUSH DE\n POP IX\n LD L,(IX+0)\n LD H,(IX+1)\n CALL compare\n JP Z,found\n LD E,(IX+4)\n LD D,(IX+5)\n JP scan\nfound:\n LD A,1\n RET\n`};
const results=[];
for(const count of [1,4,8,16,32,64])for(const [method,body]of Object.entries(routines)){
 const source=`ORG 0x100\nENTRY start\nCOUNT EQU ${count}\nstart:\n LD SP,0xFFFE\n CALL lookup\n OUT (0xF0),A\n XOR A\n OUT (0xF2),A\n HALT\nlookup:\n${body}${compare}code_end:\n`;
 const image=assembleSource(source),symbols=symbolsOf(image);const keys=Array.from({length:count},(_,i)=>'key'+String(i).padStart(5,'0'));const queries=[...keys,'missing!'];const ticks=[];
 for(const query of queries){const r=runMachine(image,{prepareMemory(m){const w=(a,v)=>{m[a]=v;m[a+1]=v>>8};for(let i=0;i<count;i++){const a=0x8000+i*(method==='linear'?4:6),p=0xA000+i*8;w(a,p);w(a+2,i+1);m.set(Buffer.from(keys[i]),p);if(method==='chained'){const b=0x8800+hash(keys[i])*2;w(a+4,m[b]|m[b+1]<<8);w(b,a);}}m.set(Buffer.from(query),0x9000);}});assert.equal(r.exitCode,0);assert.equal(r.stdout[0],query==='missing!'?0:1);ticks.push(r.state.tstates);}
 results.push({count,method,lookupCodeBytes:symbols.CODE_END-symbols.LOOKUP,indexBytes:count*(method==='linear'?4:6)+(method==='linear'?0:32),sharedKeyBytes:count*8,hitMeanTstates:ticks.slice(0,-1).reduce((a,b)=>a+b,0)/count,missTstates:ticks.at(-1)});
 fs.writeFileSync(`build/m17/lookup-${method}.asm`,source);
}
fs.writeFileSync('docs/development/results/m17/search-benchmark.json',JSON.stringify({scope:'8-byte ASCII keys; lookup-only Z80 prototypes; fixed 16 buckets and rotate-XOR byte hash; host prepares tables; includes identical entry/exit overhead; allocator, stringify, insertion and deletion not timed',results},null,2)+'\n');console.table(results);
