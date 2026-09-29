import fs from 'node:fs';
import {PerlComputer,loadBankImage} from '../../build/bank/tools.mjs';

export function createBankMachine(image,source,{ramPages=256,...options}={}) {
  const memory=loadBankImage(image,{ramPages});
  const bytes=typeof source==='string'?new TextEncoder().encode(source):source,s=image.symbols;
  if(!(bytes instanceof Uint8Array)||bytes.length>65535)throw Error('B2 source protocol requires at most 65535 bytes');
  const load=(address,data)=>{for(let i=0;i<data.length;i++){const p=memory.locate(address+i);memory.load(p.page,p.offset,Uint8Array.of(data[i]));}};
  load(s.SOURCE_BASE,bytes.subarray(0,s.SOURCE_END-s.SOURCE_BASE));
  load(s.SOURCE_LENGTH,Uint8Array.of(bytes.length&255,bytes.length>>>8));
  return new PerlComputer({memory,entry:image.entry,...options});
}
if(process.argv[1]?.endsWith('/run.mjs')) {
  const image=JSON.parse(fs.readFileSync('build/bank/runtime/image.json'));
  const machine=createBankMachine(image,process.argv[2]??'print 7;').run();
  console.log({...machine.result(),io:machine.io.slice(-12),trace:machine.trace.slice(-8),stdout:new TextDecoder().decode(Uint8Array.from(machine.stdout)),stderr:new TextDecoder().decode(Uint8Array.from(machine.stderr))});
}
