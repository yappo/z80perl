// Read-only inspection of published software records; no mapping or execution.
export const u32=(bytes,at=0)=>new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength).getUint32(at,true);
const pointer=(bytes,at=0)=>({page:bytes[at]|bytes[at+1]<<8,offset:bytes[at+2]|bytes[at+3]<<8});
const directory=(memory,root,key)=>{
  let p=root;
  for(const shift of [24,16,8,0]){
    if(p.page===65535)throw Error(`Missing directory entry ${key}`);
    p=pointer(memory.peekPhysical(p.page,p.offset+((key>>>shift)&255)*4,4));
  }
  if(p.page===65535)throw Error(`Missing object ${key}`);
  return p;
};
export function record(f,namespace,id,size=32){
  const p=directory(f.memory,pointer(f.memory.peekCpu(f.symbols[namespace],4)),id);
  return f.memory.peekPhysical(p.page,p.offset,size);
}
export function buffer(f,id){
  const d=record(f,'BF_NAMESPACE',id),length=u32(d,4),root=pointer(d,12);
  if(d[20]&1)return f.memory.peekPhysical(root.page,root.offset,length);
  const out=new Uint8Array(length);
  for(let at=0;at<length;at+=4096){const p=directory(f.memory,root,at>>>12);out.set(f.memory.peekPhysical(p.page,p.offset,Math.min(4096,length-at)),at);}
  return out;
}
export function pv(f,id){
  const v=record(f,'V32_NAMESPACE',id);
  if(v[0]!==2)throw Error('Expected a PV');
  return buffer(f,u32(v,8)).slice(u32(v,12),u32(v,12)+u32(v,16));
}
export const storedId=(f,at)=>u32(f.memory.peekCpu(at,4));
