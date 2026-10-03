// ABI 25 directory decoding only. This never updates emulated memory.
const u16=(b,p=0)=>b[p]|b[p+1]<<8;
const u32=(b,p=0)=>new DataView(b.buffer,b.byteOffset,b.byteLength).getUint32(p,true);
export const directoryPointer=(b,p=0)=>({page:u16(b,p),offset:u16(b,p+2)});
export function readDirectoryHeader(read,root){
  if(root.page===65535)return null;
  if(root.offset<64||root.offset>4080||root.offset%16)throw Error('Invalid directory header position');
  const b=read(root.page,root.offset,16),depth=b[8];
  if(depth>3)throw Error('Invalid directory depth');
  const span=2**((4-depth)*8),prefix=Math.floor(u32(b,4)/span)*span;
  return {root,child:directoryPointer(b),depth,prefix};
}
export function lookupDirectory(read,root,key){
  const h=readDirectoryHeader(read,root);
  if(!h||Math.floor(key/2**((4-h.depth)*8))*2**((4-h.depth)*8)!==h.prefix)throw Error(`Missing directory entry ${key}`);
  let p=h.child;
  for(let depth=h.depth;depth<4;depth++){
    if(p.page===65535)throw Error(`Missing directory entry ${key}`);
    if(p.offset<64||p.offset>3072||p.offset%1024!==64)throw Error('Invalid directory table position');
    const index=Math.floor(key/2**((3-depth)*8))%256;
    p=directoryPointer(read(p.page,p.offset+index*4,4));
  }
  if(p.page===65535)throw Error(`Missing directory entry ${key}`);
  return p;
}
