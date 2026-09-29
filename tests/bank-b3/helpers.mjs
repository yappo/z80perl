import {MemoryController,standardMemoryProfile,PerlComputer,assembleSource,symbolsOf} from '../../build/bank/tools.mjs';
export function allocatorFixture(body,{pages=256,maxTstates=30_000_000}={}) {
  const source=`ORG 0\nJP probe\nINCLUDE "memory-abi.inc"\nINCLUDE "page-allocator.inc"\nINCLUDE "small-allocator.inc"\nINCLUDE "id-directory.inc"\nINCLUDE "buffer.inc"\nprobe:\nDI\nLD SP,0xFFFE\n${body}\nHALT`;
  const image=assembleSource(source,'runtime/bank/probe.asm'),memory=new MemoryController(standardMemoryProfile(pages));
  for(const row of image.listing)for(let i=0;i<row.bytes.length;i++){const at=row.address+i;memory.load(0x8000+(at>>>12),at&4095,Uint8Array.of(row.bytes[i]));}
  return {memory,machine:new PerlComputer({memory,maxTstates,traceLimit:0}),symbols:symbolsOf(image)};
}
export const word=(m,a)=>m.read(a)|m.read(a+1)<<8;
