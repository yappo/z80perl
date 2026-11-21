import {MemoryController,standardMemoryProfile,PerlComputer,assembleSource,symbolsOf} from '../../build/bank/tools.mjs';
export function allocatorFixture(body,{pages=256,maxTstates=30_000_000,extraIncludes=[]}={}) {
  const source=`ORG 0\nJP probe\nINCLUDE "memory-abi.inc"\nINCLUDE "page-allocator.inc"\nINCLUDE "small-allocator.inc"\nINCLUDE "id-directory.inc"\nINCLUDE "id-directory-scan.inc"\nINCLUDE "id-record-cache.inc"\nINCLUDE "id-directory-mutation.inc"\nINCLUDE "id-record-cache-mutation.inc"\nINCLUDE "buffer.inc"\nINCLUDE "buffer-transfer.inc"\n${extraIncludes.map(n=>`INCLUDE "${n}"`).join("\n")}\nprobe:\nDI\nLD SP,0xFFFE\n${body}\nHALT`;
  const image=assembleSource(source,(process.env.BANK_SOURCE_DIRECTORY??'runtime/bank')+'/probe.asm');
  const end=Math.max(...image.listing.map(row=>row.address+row.bytes.length));
  if(end>0x4000)throw Error('Standalone memory probe code exceeds code windows 0..3');
  const profile=standardMemoryProfile(pages);
  // Component probes execute a contiguous ROM image; production uses the
  // resident gate and separate 8 KiB code pairs. Never fetch probe code from RAM.
  for(let page=2;page<Math.ceil(end/4096);page++)profile.reset[page]=0x8000+page;
  const memory=new MemoryController(profile);
  for(const row of image.listing)for(let i=0;i<row.bytes.length;i++){const at=row.address+i;memory.load(0x8000+(at>>>12),at&4095,Uint8Array.of(row.bytes[i]));}
  return {memory,machine:new PerlComputer({memory,maxTstates,traceLimit:0}),symbols:symbolsOf(image)};
}
export const word=(m,a)=>m.read(a)|m.read(a+1)<<8;
