import fs from 'node:fs';
import {assembleSource,symbolsOf,writeArtifacts} from '../../build/bank/tools.mjs';

// A software kernel in its own ROM pair. Its internal calls stay within this
// pair; public calls enter through the resident gate. It only maps data windows.
export function linkKernel(image,output='build/bank/runtime') {
  const source='ORG 0x2000\n'+['memory-abi','page-allocator','small-allocator','id-directory','buffer'].map(n=>`INCLUDE "${n}.inc"`).join('\n');
  const assembled=assembleSource(source,'runtime/bank/kernel.asm'),symbols=symbolsOf(assembled);
  const bytes=Math.max(...assembled.listing.map(r=>r.address+r.bytes.length))-0x2000;
  if(bytes>8192)throw Error('Memory kernel exceeds its ROM pair');
  const firstPage=0x8012;
  if(image.placements.some(p=>p.firstPage===firstPage))throw Error('Memory kernel page conflict');
  const pages=[new Uint8Array(4096).fill(255),new Uint8Array(4096).fill(255)];
  for(const row of assembled.listing)for(let i=0;i<row.bytes.length;i++){
    const at=row.address+i-0x2000;pages[at>>>12][at&4095]=row.bytes[i];
  }
  writeArtifacts(assembled,`${output}/kernel`);
  fs.writeFileSync(`${output}/kernel.asm`,source+'\n');
  image.placements.push({section:'kernel',firstPage,origin:0x2000,bytes});
  pages.forEach((p,i)=>image.pages.push({id:firstPage+i,bytes:[...p]}));
  image.kernel={version:1,firstPage,origin:0x2000,bytes,minimumRamPages:17,symbols,
    entries:Object.fromEntries(['mm_init','mm_page_alloc','mm_page_free','mm_small_init','mm_small_alloc','mm_small_free',
      'id_dir_init','id_dir_get','id_dir_put','id_dir_delete','id_namespace_init','id_new','id_get','id_remove',
      'buf_init','buf_new','buf_retain','buf_release','buf_page','buf_fill','buf_copy'].map(name=>[name,symbols[name.toUpperCase()]]))};
  fs.writeFileSync(`${output}/image.json`,JSON.stringify(image)+'\n');
  return image;
}
