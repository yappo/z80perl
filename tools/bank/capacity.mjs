import {inspectDestructors} from '../shared/bank-destructors.mjs';
import {readDirectoryHeader} from '../shared/bank-directory.mjs';
import {inspectBankRecords,readU32 as u32} from '../shared/bank-inspect.mjs';
const u16=(b,p=0)=>b[p]|b[p+1]<<8;
const ptr=(b,p=0)=>({page:u16(b,p),offset:u16(b,p+2)});

// Complete physical accounting at published phase boundaries, never mid-write.
// Logical categories may share buffers; the physical allocation ledger does not.
export function measureCapacity(memory,symbols) {
 const view=inspectBankRecords(memory,symbols), {all}=view;
 const resident=(a,n)=>memory.peekPhysical(14,a&4095,n);
 const ramPages=u16(resident(symbols.MM_RAM_COUNT,2)),freePages=u16(resident(symbols.MM_FREE_COUNT,2));
 const bitmap=memory.peekPhysical(16,0,4096), allocated=[];
 for(let p=17;p<ramPages;p++)if(bitmap[p>>>3]&(1<<(p&7)))allocated.push(p);
 if(allocated.length!==ramPages-17-freePages)throw Error('Allocator bitmap/count mismatch');
 const blocks=new Map(),wholePages=new Map(),smallPages=new Map(),directoryCounts={};
 function block(p,bytes,kind){
  const key=p.page*4096+p.offset;
  if(blocks.has(key))throw Error('Shared physical allocation: '+key);
  blocks.set(key,{...p,bytes,kind});
 }
 function page(p,kind){if(wholePages.has(p))throw Error('Shared physical page');wholePages.set(p,kind);}
 function directory(root,kind,leaf){
  const seen=new Set();
  function walk(p,depth){
   if(p.page===65535)return;
   if(depth===4){leaf(p);return;}
   const key=p.page*4096+p.offset;if(seen.has(key))throw Error('Directory cycle');seen.add(key);
   block(p,1024,kind);directoryCounts[kind]=(directoryCounts[kind]??0)+1;
   const b=memory.peekPhysical(p.page,p.offset,1024);
   for(let i=0;i<256;i++){const next=ptr(b,i*4);if(next.page===65535)continue;if(depth<3)walk(next,depth+1);else leaf(next);}
  }const header=readDirectoryHeader((...args)=>memory.peekPhysical(...args),root);
  if(header){block(root,16,kind+' header');walk(header.child,header.depth);}
 }
 for(const [name,records] of all){
  directory(ptr(resident(symbols[name+'_NAMESPACE'],4)),'ID directory',()=>{});
  for(const r of records.values())block(r,r.bytes.length,name+' record');
 }
 const buffers=[];
 for(const {id,bytes:b} of all.get('BF').values()){
  const length=u32(b,4),capacity=u32(b,8),p=ptr(b,12),small=!!(b[20]&1);
  if(length>capacity)throw Error('Buffer length exceeds capacity');
  if(capacity){
   if(small)block(p,capacity,'small buffer');
   else directory(p,'buffer page directory',next=>{if(next.offset!==0)throw Error('Unaligned buffer page');page(next.page,'buffer payload');});
  }
  buffers.push({id,length,capacity,small,pages:u32(b,16)});
 }
 if(symbols.R36_ACTIVE_PAGE!==undefined){const p=u16(resident(symbols.R36_ACTIVE_PAGE,2));if(p)page(p,'regular expression scratch');}
 if(symbols.IO46_ACTIVE_PAGE!==undefined){
  const p=u16(resident(symbols.IO46_ACTIVE_PAGE,2));
  if(p)page(p,'file I/O scratch');
 }
 if(symbols.M32_MODULE_PAGE!==undefined){const p=u16(resident(symbols.M32_MODULE_PAGE,2));if(p)page(p,'module control');}
 for(const d of inspectDestructors(memory,symbols)){page(d.page,'suspended destructor');const p=u16(d.read(symbols.M32_MODULE_PAGE,2));if(p)page(p,'suspended module control');}
 for(const name of ['X32','CC32'])for(const r of all.get(name).values())page(u16(r.bytes),name+' state');
 let headers=0,tail=0,freeSlotBytes=0,usedSlotBytes=0,padding=0;
 const classes=[];
 for(let c=0;c<7;c++){
  let p=u16(resident(symbols.SM_HEADS+c*2,2));
  const size=16*2**c, row={size,pages:0,used:0,free:0};
  while(p!==65535){
   if(smallPages.has(p)||wholePages.has(p))throw Error('Small page cycle/overlap');
   smallPages.set(p,c);const b=memory.peekPhysical(p,0,64),slots=Math.floor(4032/size);
   if(b[2]!==c||b[3]!==0xa7||u16(b,6)!==slots)throw Error('Invalid small page header');
   let used=0;
   for(let i=0;i<slots;i++)if(b[16+(i>>>3)]&(1<<(i&7))){
    used++;const key=p*4096+64+i*size,r=blocks.get(key);
    if(!r||r.bytes>size)throw Error('Unaccounted or oversized small allocation: '+key);
    padding+=size-r.bytes;blocks.delete(key);
   }
   if(used!==u16(b,4))throw Error('Small bitmap/count mismatch');
   row.pages++;row.used+=used;row.free+=slots-used;
   headers+=64;tail+=4032-slots*size;freeSlotBytes+=(slots-used)*size;usedSlotBytes+=used*size;
   p=u16(b);
  }
  classes.push(row);
 }
 if(blocks.size)throw Error('Published allocation is not live in small allocator');
 const accounted=new Set([...smallPages.keys(),...wholePages.keys()]);
 if(accounted.size!==allocated.length||allocated.some(p=>!accounted.has(p)))throw Error('Allocated page is unaccounted');
 const vectors=[...all.get('VC').values()].map(r=>({id:r.id,length:u32(r.bytes),capacity:u32(r.bytes,4),width:u16(r.bytes,12),bufferId:u32(r.bytes,8)}));
 const vectorById=new Map(vectors.map(v=>[v.id,v]));
 const details={}, categorizeVector=(kind,id)=>{const v=vectorById.get(id);if(!v)return;(details[kind]??=[]).push(v);};
 const names=new Set(),pv=new Set();
 const valueKinds={};
 for(const {bytes:b} of all.get('V32').values()){
  const kind=['undef','IV','PV','CV','AV','AELEM','HV','HELEM','RV','SUBSTR','PAD'][b[0]]??'unknown';
  valueKinds[kind]=(valueKinds[kind]??0)+1;
  if(b[0]===2)pv.add(u32(b,8));
  if([3,4,6,10].includes(b[0]))categorizeVector(kind,u32(b,8));
 }
 for(const r of all.get('B32').values())names.add(u32(r.bytes));
 for(const r of all.get('FN32').values())names.add(u32(r.bytes,4));
 for(const r of all.get('U32').values()){
  names.add(u32(r.bytes,28));
  for(const [at,kind] of [[4,'OP IDs'],[8,'location IDs'],[16,'binding IDs'],[20,'function IDs']])categorizeVector(kind,u32(r.bytes,at));
 }
 for(const {state:b} of view.contexts)for(const [at,kind] of [[0x190,'call stack'],[0x2a8,'loop stack'],[0x88,'scope stack'],[0xa0,'mark stack']])categorizeVector(kind,u32(b,at));
 for(const {state:b} of view.contexts)for(const frame of view.vector(u32(b,0x2a8))){
  if((frame[16]&11)!==10||!u32(frame,60)||symbols.PM32_BYTES===undefined)continue;
  const id=u32(frame,60);categorizeVector('sort continuation',id);
  const bytes=Uint8Array.from(view.vector(id).flatMap(r=>[...r]));
  if(bytes.length===symbols.PM32_BYTES)for(const [at,kind] of [[0,'sort first array'],[4,'sort second array'],[8,'sort merge stack']])categorizeVector(kind,u32(bytes,at));
 }
 for(const {state:b} of view.contexts){const sv=all.get('V32').get(u32(b,4));if(sv)categorizeVector('value stack',u32(sv.bytes,8));}
 for(const {state:b} of view.compilers){categorizeVector('parser stack',u32(b,4));categorizeVector('compiler scopes',u32(b,8));}
 categorizeVector('saved machine frames',u32(resident(symbols.M32_FRAMES,4)));
 const subset=ids=>buffers.filter(b=>ids.has(b.id)).reduce((s,b)=>({length:s.length+b.length,capacity:s.capacity+b.capacity}),{length:0,capacity:0});
 return {ramPages,freePages,dynamicPages:allocated.length,dynamicBytes:allocated.length*4096,
  physical:{smallPages:smallPages.size,wholePages:wholePages.size,wholePageKinds:Object.fromEntries([...new Set(wholePages.values())].map(k=>[k,[...wholePages.values()].filter(v=>v===k).length])),headers,tail,freeSlotBytes,usedSlotBytes,padding,classes,directoryCounts},
  logical:{namespaces:Object.fromEntries([...all].map(([k,rs])=>[k,{objects:rs.size,bytes:[...rs.values()].reduce((n,r)=>n+r.bytes.length,0)}])),valueKinds,names:subset(names),pv:subset(pv),buffers,vectors,vectorRoles:details,
   bufferSpareBytes:buffers.reduce((n,b)=>n+b.capacity-b.length,0),vectorSpareBytes:vectors.reduce((n,v)=>n+(v.capacity-v.length)*v.width,0)}};
}
