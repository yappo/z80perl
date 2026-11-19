import { MemoryController, standardMemoryProfile } from './memory-controller.mjs';

export const BANK_IMAGE_VERSION = 1;
// Archived ABI24 binaries can be loaded for baseline timing; current readers
// and sessions use ABI68 exclusively. Loading does not interpret their data.
export function loadBankImage(image, { ramPages = 256 } = {}) {
  if(image?.version!==BANK_IMAGE_VERSION||![24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63,64,65,66,67,68].includes(image.abi)||image.entry!==0||!Array.isArray(image.pages)||!Array.isArray(image.placements))throw Error('Unsupported bank image/version/ABI');
  const romPages=image.abi>=45?image.romPages:64;
  if(!Number.isInteger(romPages)||romPages<2||romPages>0x8000)throw Error('Invalid installed ROM size');
  const profile=standardMemoryProfile(ramPages),seen=new Set(),covered=new Set();
  profile.ranges=profile.ranges.map(r=>r.kind==='rom'?{...r,count:romPages}:r);
  for(const p of image.placements) {
    const data=p.kind==='data',count=data?p.pageCount:2;
    if((p.kind!==undefined&&p.kind!=='data')||!Number.isInteger(p.firstPage)||p.firstPage<0x8000||
       !Number.isInteger(count)||count<1||p.firstPage+count>0x8000+romPages||
       !Number.isInteger(p.bytes)||p.bytes<1||p.bytes>count*4096||
       (data&&((p.origin!==0x4000&&!(image.abi>=60&&p.origin===0xD000))||Math.ceil(p.bytes/4096)!==count))||
       (!data&&p.origin!==(p.firstPage===0x8000?0:0x2000)))throw Error('Invalid bank section placement');
    for(let id=p.firstPage;id<p.firstPage+count;id++){if(covered.has(id))throw Error('Overlapping physical placement');covered.add(id);}
  }
  for(const p of image.pages) {
    if(!covered.has(p.id)||seen.has(p.id)||!Array.isArray(p.bytes)||p.bytes.length!==4096||p.bytes.some(b=>!Number.isInteger(b)||b<0||b>255))throw Error('Invalid or duplicate image page');
    seen.add(p.id);
  }
  if(seen.size!==covered.size||!seen.has(0x8000)||!seen.has(0x8001))throw Error('Incomplete bank image');
  const boot=image.bootProfile;
  if(!boot||boot.bytes!==16||!Number.isInteger(boot.offset)||boot.offset<0||boot.offset>4080||
    ![0x8000,0x8001].includes(boot.page)||boot.cpuAddress!==(boot.page-0x8000)*4096+boot.offset)throw Error('Invalid boot profile location');
  const data=image.pages.find(p=>p.id===boot.page).bytes,words=Array.from({length:8},(_,i)=>data[boot.offset+i*2]|data[boot.offset+i*2+1]<<8);
  if(words.some((v,i)=>v!==[0x4d42,1,4096,0,256,0x8000,romPages,16][i]))throw Error('Invalid boot profile contents');
  const memory=new MemoryController(profile);
  for(const p of image.pages)memory.load(p.id,0,Uint8Array.from(p.bytes));
  // Wiring metadata in boot ROM. This supplies installed capacity, not an
  // allocation decision or an emulated device command.
  memory.load(boot.page,boot.offset+8,Uint8Array.of(ramPages&255,ramPages>>>8));
  return memory;
}
