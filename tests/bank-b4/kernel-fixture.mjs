import fs from 'node:fs';
import {assembleSource,symbolsOf,loadBankImage,PerlComputer} from '../../build/bank/tools.mjs';
const inverse={Z:'NZ',NZ:'Z',C:'NC',NC:'C',PE:'PO',PO:'PE',P:'M',M:'P'};

// Run an assembly-only driver against the actual linked kernel and resident
// gate. The host loads instruction bytes, never creates managed SVs or OPs.
export function kernelFixture(body,{pages=128,maxTstates=100_000_000,input,storage,stdin,scratchBytes=0}={}){
  const image=JSON.parse(fs.readFileSync(process.env.BANK_IMAGE_PATH??'build/bank/runtime/image.json'));
  const k=image.kernel,lines=[],imports=new Set();let serial=0;
  for(const source of body.split('\n')){
    const branch=source.trim().match(/^(CALL|JP|JR)\s+(?:(NZ|Z|NC|C|PO|PE|P|M),\s*)?(\w+)$/i);
    if(branch&&k.symbolPages[branch[3].toUpperCase()]!==undefined){
      const [,op,condition,target]=branch,name=target.toUpperCase(),skip='probe_skip_'+serial++;
      if(condition)lines.push('JP '+inverse[condition.toUpperCase()]+','+skip);
      if(k.symbolPages[name]===0x8000)lines.push('CALL '+k.symbols[name]);
      else lines.push('CALL '+image.symbols.BANK_CALL,'DW '+k.symbolPages[name]+','+k.symbols[name]);
      if(op.toUpperCase()!=='CALL')lines.push('RET');
      if(condition)lines.push(skip+':');
    }else if(/^\s*JR\s/i.test(source))lines.push(source.replace(/\bJR\b/i,'JP'));
    else lines.push(source);
    for(const token of source.match(/[A-Za-z_]\w*/g)??[])if(k.symbols[token.toUpperCase()]!==undefined)imports.add(token.toUpperCase());
  }
  const equ=[...imports].map(name=>name+' EQU '+k.symbols[name]);
  const source='ORG 0x4000\n'+equ.join('\n')+'\nDI\nLD SP,0xFFFE\nXOR A\nLD (0xF000),A\n'+lines.join('\n')+'\nHALT';
  const probe=assembleSource(source,'runtime/bank/linked-probe.asm');
  if(!Number.isInteger(scratchBytes)||scratchBytes<0||scratchBytes>4096)throw Error('Invalid probe scratch size');
  const end=Math.max(...probe.listing.map(row=>row.address+row.bytes.length));if(end>0x5000-scratchBytes)throw Error('Kernel driver overlaps reserved window 4 scratch');
  const memory=loadBankImage(image,{ramPages:pages});
  for(const row of probe.listing)for(let i=0;i<row.bytes.length;i++)memory.load(4,(row.address+i)&4095,Uint8Array.of(row.bytes[i]));
  return {memory,machine:new PerlComputer({memory,entry:0x4000,maxTstates,traceLimit:0,input,storage,stdin}),symbols:{...k.symbols,...symbolsOf(probe)},image};
}
