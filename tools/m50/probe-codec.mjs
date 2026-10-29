import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import {spawnSync} from 'node:child_process';
import {fileURLToPath} from 'node:url';
import {assembleSource,symbolsOf,MemoryController,standardMemoryProfile,PerlComputer} from '../../build/bank/tools.mjs';

const library=fs.readFileSync('runtime/bank/unicode-codec.inc','utf8');
const drivers=new Map();
for(const op of ['encode','decode']){
 const init=op==='decode'?'LD HL,0x6FF8\nLD A,(0xE831)\nLD B,A\n':'';
 const image=assembleSource('ORG 0\nDI\nLD SP,0xFFFE\n'+init+'CALL u50_'+op+'\nJP C,failed\nLD (0xE830),A\nXOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A\nHALT\n'+library);
 drivers.set(op,{image,symbols:symbolsOf(image)});
}
function fixture(op,{value=0n,bytes=[],mode=0}={}){
 const {image,symbols}=drivers.get(op),memory=new MemoryController(standardMemoryProfile());
 for(const row of image.listing)for(let i=0;i<row.bytes.length;i++){const p=memory.locate(row.address+i);memory.load(p.page,p.offset,Uint8Array.of(row.bytes[i]));}
 const poke=(at,b)=>{for(let i=0;i<b.length;i++)memory.write(at+i,b[i]);};
 poke(symbols.U50_VALUE,Array.from({length:8},(_,i)=>Number((value>>BigInt(i*8))&255n)));
 poke(0x6FF8,bytes);memory.write(0xE831,bytes.length);memory.write(symbols.U50_MODE,mode);
 return {symbols,machine:new PerlComputer({memory,maxTstates:100000,traceLimit:0})};
}
function valueOf(memory,s){const b=memory.peekCpu(s.U50_VALUE,8);let n=0n;for(let i=7;i>=0;i--)n=n*256n+BigInt(b[i]);return n;}
export function codecProbe(){
 const rows=[];
 function run(name,op,options,expected){const f=fixture(op,options);f.machine.run();assert.equal(f.machine.exitCode,expected,name+': '+f.machine.fault);const row={name,operation:op,status:expected,tstates:f.machine.cpu.getState().tstates};rows.push(row);return f;}
 const points=[0n,1n,65n,127n,128n,233n,255n,256n,2047n,2048n,0xd7ffn,0xd800n,0xdfffn,0xe000n,0xffffn,0x10000n,0x1f600n,0x10ffffn,0x110000n,0x1fffffn,0x200000n,0x3ffffffn,0x4000000n,0x7fffffffn,0x80000000n,0xffffffffn,0xfffffffffn,0x1000000000n,0x7fffffffffffffffn];
 for(const n of points){
  const ref=spawnSync('build/m0/reference/perl-5.44.0/perl',['-e','my $s=chr('+n+');utf8::encode($s);print unpack("H*",$s);']);assert.equal(ref.status,0,String(ref.stderr));
  const hex=ref.stdout.toString(),bytes=Buffer.from(hex,'hex');
  const e=run('U+'+n.toString(16),'encode',{value:n},0),len=e.machine.memory.read(0xE830);assert.equal(len,bytes.length);assert.deepEqual(Buffer.from(e.machine.memory.peekCpu(e.symbols.U50_ENCODED,len)),bytes);
  const d=run('U+'+n.toString(16),'decode',{bytes},0);assert.equal(valueOf(d.machine.memory,d.symbols),n);assert.equal(d.machine.memory.read(0xE830),bytes.length);
  const strict=n>0x10ffffn||n>=0xd800n&&n<=0xdfffn;
  run('scalar-U+'+n.toString(16),'decode',{bytes,mode:1},strict?4:0);
  if(bytes.length>1)for(let i=1;i<bytes.length;i++)run('partial-U+'+n.toString(16)+'-'+i,'decode',{bytes:bytes.subarray(0,i)},1);
 }
 for(const [hex,status] of [['',1],['80',2],['c080',2],['c1bf',2],['c220',2],['e08080',5],['f0808080',5],['f880808080',5],['fc8080808080',5],['fe808080808080',5],['ff808080808080808080808080',5],['ff808880808080808080808080',3],['ffbfbfbfbfbfbfbfbfbfbfbfbf',3]])run('invalid-'+hex,'decode',{bytes:Buffer.from(hex,'hex')},status);
 run('above-IV-MAX','encode',{value:0x8000000000000000n},3);
 for(const op of ['encode','decode']){
  const f=fixture(op,{value:0x7fffffffffffffffn,bytes:Buffer.from('ff8087bfbfbfbfbfbfbfbfbfbf','hex')});
  const target=f.symbols[op==='encode'?'U50_ENCODE_SHIFT':'U50_SHIFT_BYTE'];
  f.machine.advanceObserved(50000,m=>{const s=m.cpu.getState();return !s.queueDepth&&s.registers.pc===target;});
  assert.equal(f.machine.cpu.getState().registers.pc,target);
  const second=PerlComputer.restore(f.machine.snapshot());f.machine.run();second.run();
  assert.equal(f.machine.exitCode,0);assert.deepEqual(second.memory.snapshot(),f.machine.memory.snapshot());assert.equal(second.cpu.getState().tstates,f.machine.cpu.getState().tstates);
  rows.push({name:op+'-snapshot',status:0,tstates:f.machine.cpu.getState().tstates});
 }
 const size=Math.max(...drivers.get('encode').image.listing.map(r=>r.address+r.bytes.length));
 return {purpose:'Z80 codec prototype; production Perl runtime not connected',perl:'5.44.0',codeAndDriverBytes:size,scratchBytes:38,rows};
}
if(process.argv[1]&&path.resolve(process.argv[1])===fileURLToPath(import.meta.url)){
 const result=codecProbe();fs.mkdirSync('build/m50',{recursive:true});fs.writeFileSync('build/m50/codec-probe.json',JSON.stringify(result,null,2)+'\n');console.log(JSON.stringify({checks:result.rows.length,codeAndDriverBytes:result.codeAndDriverBytes,scratchBytes:result.scratchBytes}));
}
