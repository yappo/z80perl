import fs from 'node:fs';
import {PerlComputer,loadBankImage,ByteInput,encodeSources} from '../../build/bank/tools.mjs';

export function createBankMachine(image,source,{ramPages=256,name='(source)',maxTstates=400_000_000,...options}={}) {
  const memory=loadBankImage(image,{ramPages});
  const bytes=typeof source==='string'?new TextEncoder().encode(source):source;
  const input=new ByteInput(encodeSources([{name,bytes}]));
  return new PerlComputer({memory,input,entry:image.entry,maxTstates,...options});
}
if(process.argv[1]?.endsWith('/run.mjs')) {
  const image=JSON.parse(fs.readFileSync('build/bank/runtime/image.json'));
  const machine=createBankMachine(image,process.argv[2]??'print 7;').run();
  console.log({...machine.result(),io:machine.io.slice(-12),trace:machine.trace.slice(-8),stdout:new TextDecoder().decode(Uint8Array.from(machine.stdout)),stderr:new TextDecoder().decode(Uint8Array.from(machine.stderr))});
}
