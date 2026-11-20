import {inspectDestructors} from './bank-destructors.mjs';
import {readDirectoryHeader,lookupDirectory} from './bank-directory.mjs';
// Read-only ABI 54 inspection. This follows published physical directories;
// it never selects a CPU window, allocates a record, or executes Perl work.
const u16=(b,p=0)=>b[p]|b[p+1]<<8;
export const readU32=(b,p=0)=>new DataView(b.buffer,b.byteOffset,b.byteLength).getUint32(p,true);
const pointer=(b,p=0)=>({page:u16(b,p),offset:u16(b,p+2)});
export function inspectBankRecords(memory,symbols){
 const u32=readU32,all=new Map();
 const roots=['BF','VC','V32','U32','O32','T32','B32','FN32','X32','CC32'];
 const sizes={U32:128,FN32:64,T32:64};
 for(const name of roots){
  const records=new Map(),visited=new Set();
  function walk(p,depth,key){
   if(p.page===65535)return;
   if(depth===4){records.set(key,{id:key,...p,bytes:memory.peekPhysical(p.page,p.offset,sizes[name]??32)});return;}
   if(p.offset>3072)throw Error('Invalid directory position');
   const identity=p.page*4096+p.offset;
   if(visited.has(identity))throw Error('Directory cycle or shared node');visited.add(identity);
   const bytes=memory.peekPhysical(p.page,p.offset,1024);
   for(let i=0;i<256;i++){const next=pointer(bytes,i*4);if(next.page===65535)continue;const id=key+i*2**((3-depth)*8);
    if(depth<3)walk(next,depth+1,id);
    else records.set(id,{id,...next,bytes:memory.peekPhysical(next.page,next.offset,sizes[name]??32)});
   }
  }
  const header=readDirectoryHeader((...args)=>memory.peekPhysical(...args),pointer(memory.peekCpu(symbols[name+'_NAMESPACE'],4)));
  if(header)walk(header.child,header.depth,header.prefix);all.set(name,records);
 }
 const get=(name,id)=>{const r=all.get(name).get(id);if(!r)throw Error(`Missing ${name} ID ${id}`);return r.bytes;};
 function buffer(id){
  const b=get('BF',id),length=u32(b,4),root=pointer(b,12);
  if(length===0)return new Uint8Array();
  if(b[20]&1)return memory.peekPhysical(root.page,root.offset,length);
  const out=new Uint8Array(length);
  for(let at=0;at<length;at+=4096){const p=lookupDirectory((...args)=>memory.peekPhysical(...args),root,at/4096);
   out.set(memory.peekPhysical(p.page,p.offset,Math.min(4096,length-at)),at);
  }return out;
 }
 function vector(id){
  if(!id)return [];
  const v=get('VC',id),length=u32(v),capacity=u32(v,4),width=u16(v,12),dataId=u32(v,8);
  if(![1,2,4,8,16,32,64].includes(width)||length>capacity)throw Error('Invalid vector layout');
  const data=dataId?buffer(dataId):new Uint8Array();
  if(capacity*width>data.length)throw Error('Vector exceeds its buffer');
  return Array.from({length},(_,i)=>data.slice(i*width,(i+1)*width));
 }
 const contexts=[...all.get('X32').values()].map(r=>({...r,state:memory.peekPhysical(u16(r.bytes),0,4096)}));
 const compilers=[...all.get('CC32').values()].map(r=>({...r,state:memory.peekPhysical(u16(r.bytes),0,4096)}));
 return {all,get,buffer,vector,contexts,compilers};
}

// At a completed OP boundary, count ownership from object fields, not from
// their stored refcounts. Transient handler scratch is intentionally excluded.
export function checkBankOwnership(memory,symbols,{unitRoots=[],valueRoots=[],machineRoots=false}={}){
 const view=inspectBankRecords(memory,symbols),{all,get,vector,contexts,compilers}=view,u32=readU32;
 const destructors=inspectDestructors(memory,symbols),suspended=new Set(destructors.map(d=>u32(d.read(symbols.M32_EXECUTION,4))));
 const numericCaches=new Set(),weakReferences=new Set();
 const counts={V32:new Map(),U32:new Map(),BF:new Map()},problems=[];
 const add=(type,id,owner)=>{if(!id)return;const c=counts[type];if(!all.get(type).has(id))problems.push(`${owner} holds missing ${type} ${id}`);c.set(id,(c.get(id)??0)+1);};
 const sv=(id,owner)=>add('V32',id,owner),unit=(id,owner)=>add('U32',id,owner),buf=(id,owner)=>add('BF',id,owner);
 if(symbols.SI53_ENABLED!==undefined&&memory.read(symbols.SI53_ENABLED))for(let i=0;i<16;i++)buf(u32(memory.peekCpu(symbols.SI53_FIRST+i*16,4)),`short-string buffer cache ${i}`);
 for(const name of ['EX32_VALUE','EX32_KEY','EX32_SAVED'])if(symbols[name]!==undefined)sv(u32(memory.peekCpu(symbols[name],4)),name);
 if(symbols.RG36_STATE!==undefined)sv(u32(memory.peekCpu(symbols.RG36_STATE,4)),'current regex match');
 for(const id of unitRoots)unit(id,'external root');
 for(const id of valueRoots)sv(id,'external value root');
 const moduleOwners=p=>{if(p){const b=memory.peekPhysical(p,0,48);sv(u32(b),'source catalogue');buf(u32(b,32),'module pending source');buf(u32(b,36),'module pending name');sv(u32(b,40),'module pending PV');sv(u32(b,12),'module result');for(const row of vector(u32(b,4))){for(const at of [0,4,16,20,24])sv(u32(row,at),'module frame');unit(u32(row,8),'module caller unit');}if(symbols.PH32_QUEUE!==undefined){for(const row of vector(u32(memory.peekPhysical(p,768,4))))sv(u32(row),'phase queue');sv(u32(memory.peekPhysical(p,796,4)),'phase pending');}if(symbols.ML48_IO!==undefined)sv(u32(memory.peekPhysical(p,symbols.ML48_IO&4095,4)),'module file IO');const t=memory.peekPhysical(p,512,8);sv(u32(t),'module path temporary');sv(u32(t,4),'module path temporary');}};
 if(machineRoots){
  unit(u32(memory.peekCpu(symbols.M32_UNIT,4)),'machine current unit');
  sv(u32(memory.peekCpu(symbols.M32_GLOBAL,4)),'machine global map');
  if(symbols.I47_ROOT!==undefined)sv(u32(memory.peekCpu(symbols.I47_ROOT,4)),'machine stream state');
  if(symbols.W41_RUNTIME!==undefined)sv(u32(memory.peekCpu(symbols.W41_RUNTIME,4)),'runtime warnings');
  sv(u32(memory.peekCpu(symbols.M32_STASH,4)),'machine package registry');
  if(symbols.M32_MODULE_PAGE!==undefined)moduleOwners(u16(memory.peekCpu(symbols.M32_MODULE_PAGE,2)));
  for(const row of vector(u32(memory.peekCpu(symbols.M32_FRAMES,4))))unit(u32(row),'machine saved unit');
 }
 if(symbols.T59_ARGS!==undefined){
  const tieOwners=(read,label)=>{for(const name of ['T59_VALUE','T59_ARGS','T59_NAME','T59_RESULT','T59_OLD'])sv(u32(read(symbols[name],4)),label+' '+name);};
  tieOwners((a,n)=>memory.peekCpu(a,n),'magic working state');
  for(const d of destructors)tieOwners((a,n)=>memory.peekPhysical(d.page,0xa00+a-symbols.DT35_ROOT,n),'suspended magic');
 }
 for(const d of destructors){
  for(const at of [4,8,16,20,...(symbols.DT59_DEFAULT!==undefined?[112,116]:[])])sv(u32(d.state,at),`destructor ${d.page} field ${at}`);
  for(const name of ['EX32_VALUE','EX32_KEY','EX32_SAVED'])sv(u32(d.read(symbols[name],4)),`suspended ${name}`);
  if(machineRoots){
   unit(u32(d.read(symbols.M32_UNIT,4)),'suspended machine unit');
   moduleOwners(u16(d.read(symbols.M32_MODULE_PAGE,2)));
   for(const row of vector(u32(d.read(symbols.M32_FRAMES,4)))){unit(u32(row),'suspended saved unit');suspended.add(u32(row,8));}
  }
 }
 for(const {id,bytes:b} of all.get('VC').values()){buf(u32(b,8),`vector ${id}`);if(b[14]&2)buf(u32(b,16),`vector ${id} hash index`);}
 if(symbols.DG53_MISSING_CLASS!==undefined)buf(u32(memory.peekCpu(symbols.DG53_MISSING_CLASS,4)),'global cleanup missing method cache');
 if(symbols.HX_NEW!==undefined)buf(u32(memory.peekCpu(symbols.HX_NEW,4)),'unpublished hash index');
 for(const {id,bytes:b} of all.get('U32').values()){
  if(b[40]&128)unit(id,`unit ${id} cache teardown`);
  sv(u32(b,52),`unit ${id} package registry`);
  sv(u32(b,56),`unit ${id} range state`);
  sv(u32(b,60),`unit ${id} anonymous prototypes`);
  sv(u32(b,68),`unit ${id} compiled symbols`);
  if(symbols.PROTOTYPE56_STORE!==undefined)sv(u32(b,76),`unit ${id} prototypes`);
  sv(u32(b,12),`unit ${id} constant pool`);buf(u32(b,24),`unit ${id} source`);buf(u32(b,28),`unit ${id} name`);
  for(const [offset,space] of [[4,'O32'],[8,'T32'],[16,'B32'],[20,'FN32']])for(const slot of vector(u32(b,offset))){const child=u32(slot);if(child&&!all.get(space).has(child))problems.push(`unit ${id} holds missing ${space} ${child}`);}
 }
 for(const {id,bytes:b} of all.get('T32').values())if(symbols.CC40_HASH!==undefined){sv(u32(b,32),`location ${id} package`);sv(u32(b,24),`location ${id} hint snapshot`);if(symbols.CC41_WARNING!==undefined)sv(u32(b,20),`location ${id} warnings`);
  // The unit constant pool owns this filename; locations only borrow it.
  if(symbols.CC59_LINE_ACTIVE!==undefined&&u32(b,36)&&!all.get('BF').has(u32(b,36)))problems.push(`location ${id} borrows missing source name ${u32(b,36)}`);
 }
 for(const {id,bytes:b} of all.get('B32').values()){
  buf(u32(b),`binding ${id}`);
  if(b[12]&16){
   const target=all.get('B32').get(u32(b,28))?.bytes;
   if(!target||!(target[12]&1)||(target[12]&6)!==(b[12]&6)||u32(target,16)!==u32(b,16))
    problems.push(`our binding ${id} has an invalid package target`);
  }
 }
 for(const {id,bytes:b} of all.get('FN32').values()){buf(u32(b,4),`function ${id}`);if(!(get('U32',u32(b))[40]&64))sv(u32(b,56),`function ${id} code roots`);}
 for(const {id,bytes:b} of all.get('V32').values()){
  const owner=`SV ${id}`,payload=u32(b,8);
  if(u32(b,4))buf(u32(b,24),owner+' class'); // Zero-ref records use +24 for the release queue.
  switch(b[0]){
   case 0:case 1:case 13:case 15:case 16:case 17:break;
   case 2:buf(payload,owner);if(u32(b,20)){buf(u32(b,20),owner+' numeric cache');numericCaches.add(u32(b,20));}break;
   case 12:sv(u32(b,12),owner+' regex source');sv(u32(b,20),owner+' regex prototype');if(payload&&!all.get('VC').has(payload))problems.push(owner+' holds missing regex program');break;
   case 11:sv(u32(b,12),owner+' glob slots');buf(payload,owner+' display');buf(u32(b,20),owner+' name');break;
   case 3:if((b[1]&32)&&u32(b,4)>1)sv(u32(b,20),owner+' stub GV');if(b[1]&4){sv(payload,owner+' constant');break;}if(!(b[1]&16)||u32(b,4)>1)unit(u32(b,12),owner);sv(u32(b,28),owner+' first activation');for(const row of vector(payload))sv(u32(row,4),owner+' capture');break;
   case 4:for(const row of vector(payload))sv(u32(row),owner+' element');sv(u32(b,20),owner+' array length scalar');break;
   case 5:sv(payload,owner+' referent');break;
   case 8:
    if(b[3]&16){weakReferences.add(id);if(!all.get('V32').has(payload))problems.push(owner+' holds a missing weak referent');}
    else sv(payload,owner+' referent');
    break;
   case 6:if(symbols.TIE59_OBJECT!==undefined)sv(u32(b,20),owner+' tie object');if(b[1]&4)buf(u32(b,12),owner+' package name');if(b[1]&8)sv(u32(b,12),owner+' package index');for(const row of vector(payload)){buf(u32(row),owner+' key');sv(u32(row,4),owner+' value');}break;
   case 7:sv(payload,owner+' container');buf(u32(b,12),owner+' key');if(symbols.TIE59_OBJECT!==undefined)sv(u32(b,20),owner+' FETCH result');break;
   case 19:sv(payload,owner+' hints value');buf(u32(b,12),owner+' hints key');break;
   case 23:sv(u32(b,20),owner+' debugger detached scalar');break;
   case 24:buf(u32(b,16),owner+' shared file position');buf(payload,owner+' IO state');buf(u32(b,20),owner+' DATA source');sv(u32(b,12),owner+' shared stream');break;
   case 29:case 28:case 27:case 26:case 25:sv(u32(b,20),owner+' line-number cache');break;
   case 22:case 21:case 20:case 18:sv(u32(b,20),owner+' hints read cache');break;
   case 14:case 9:sv(payload,owner+' target');sv(u32(b,20),owner+' cache');break;
   case 10:if(b[1]&4)sv(u32(b,12),owner+' code roots');sv(u32(b,28),owner+' child prototypes');for(const row of vector(payload))sv(u32(row,4),owner+' pad');break;
   default:problems.push(`Unknown SV tag ${b[0]}`);
  }
 }
 if(symbols.WR57_HEAD!==undefined){
  const seen=new Set();let previous=0,current=u32(memory.peekCpu(symbols.WR57_HEAD,4));
  while(current){
   if(seen.has(current)){problems.push('Weak reference list has a cycle');break;}
   seen.add(current);const b=all.get('V32').get(current)?.bytes;
   if(!b||!weakReferences.has(current)){problems.push('Weak reference list contains an invalid RV '+current);break;}
   if(u32(b,16)!==previous)problems.push('Weak reference has an invalid previous link '+current);
   previous=current;current=u32(b,12);
  }
  for(const id of weakReferences)if(!seen.has(id))problems.push('Weak reference is missing from the list '+id);
 }
 for(const id of numericCaches){
  if(!all.get('BF').has(id))continue;
  const bytes=view.buffer(id);
  if(bytes.length!==32){problems.push(`Scalar cache ${id} has invalid size`);continue;}
  buf(u32(bytes),`numeric cache ${id} original bytes`);
 }
 let evalFrames=0;
 for(const {id,bytes,state:s} of contexts){
  unit(u32(bytes,4),`execution ${id}`);
  if(symbols.X32_USE_ROOT_PAD!==undefined)sv(u32(s,symbols.X32_USE_ROOT_PAD-0xc000),`execution ${id} compile-time root pad`);
  if(symbols.X32_PHASE_SEEDS!==undefined)sv(u32(s,symbols.X32_PHASE_SEEDS-0xc000),`execution ${id} phase seeds`);
  if(symbols.X32_PHASE_VALUE!==undefined)sv(u32(s,symbols.X32_PHASE_VALUE-0xc000),`execution ${id} phase reference`);
  if(symbols.X32_REQUEST!==undefined)sv(u32(s,symbols.X32_REQUEST-0xc000),`execution ${id} module request`);
  if(symbols.X32_SLICE_BASE!==undefined)sv(u32(s,symbols.X32_SLICE_BASE-0xc000),`execution ${id} slice source`);
  if(symbols.X32_SLICE_INPUT!==undefined)sv(u32(s,symbols.X32_SLICE_INPUT-0xc000),`execution ${id} slice indices`);
  if(symbols.X32_IV_TEMP!==undefined)sv(u32(s,symbols.X32_IV_TEMP-0xc000),`execution ${id} integer temporary`);
  for(const at of [4,0x80,0x84,0x194,0x198,0x1a0,0x280])sv(u32(s,at),`execution ${id} field ${at}`);
  if(symbols.X32_LOCALS!==undefined)for(const row of vector(u32(s,symbols.X32_LOCALS-0xc000))){buf(u32(row),`execution ${id} saved local name`);sv(u32(row,4),`execution ${id} saved local value`);sv(u32(row,8),`execution ${id} saved local container`);if(symbols.CC41_WARNING!==undefined&&[129,132,134].includes(row[20]))sv(u32(row,24),`execution ${id} saved local warnings`);}
  if(symbols.HK32_FRAMES!==undefined){
   for(const row of vector(u32(s,symbols.HK32_FRAMES-0xc000))){sv(u32(row),row[11]===1&&row[15]?`execution ${id} suspended redefinition operands`:`execution ${id} suspended diagnostic`);if(row[11]===12){sv(u32(row,12),`execution ${id} length source`);sv(u32(row,16),`execution ${id} length snapshot`);}if(row[11]===11)sv(u32(row,20),`execution ${id} suspended pack`);if(row[11]===10)sv(u32(row,28),`execution ${id} suspended Unicode print value`);if([3,10].includes(row[11]))sv(u32(row,24),`execution ${id} suspended print IO`);if(row[11]===5)buf(u32(row,20),`execution ${id} suspended list assignment`);if(row[11]===7)sv(u32(row,20),`execution ${id} suspended ARGV read`);if(row[11]===2&&row[17])sv(u32(row,20),`execution ${id} converting scalar`);}
   if(symbols.AZ42_SAVED!==undefined)buf(u32(s,symbols.AZ42_SAVED-0xc000),`execution ${id} list assignment before hook`);
   if(symbols.WN42_TARGET!==undefined)sv(u32(s,symbols.WN42_TARGET-0xc000),`execution ${id} converting scalar after hook`);
   if(symbols.PW56_FRAME!==undefined){for(const name of ['PW56_FRAME','PW56_VALUE'])sv(u32(s,symbols[name]-0xc000),`execution ${id} ${name}`);buf(u32(s,symbols.PW56_BUFFER-0xc000),`execution ${id} pack snapshot buffer`);}
   for(const name of ['HK32_VALUE','HK32_CODE','HK32_KEY','WP47_IO','WP52_PV','UL56_SOURCE','UL56_SNAPSHOT'])sv(u32(s,symbols[name]-0xc000),`execution ${id} ${name}`);
  }
  const calls=vector(u32(s,0x190)),evalCount=calls.filter(frame=>(frame[60]===1||frame[60]===2)).length;evalFrames+=evalCount;
  if(symbols.X32_EVAL_COUNT!==undefined&&u32(s,symbols.X32_EVAL_COUNT-0xc000)!==evalCount)problems.push(`execution ${id} eval count disagrees with its frames`);
  for(const frame of calls){if(frame[60]===7)sv(u32(frame,44),`execution ${id} substitution state`);if(frame[60]>2&&frame[60]!==6&&frame[60]!==7)problems.push(`execution ${id} has an invalid call frame kind`);for(const at of [8,12,16,36,48])sv(u32(frame,at),`execution ${id} call field ${at}`);}
  for(const frame of vector(u32(s,symbols.X32_LOOPS-0xc000))){
   for(const at of [24,28])sv(u32(frame,at),`execution ${id} loop field ${at}`);
   if(frame[16]&8)for(const at of [48,56])sv(u32(frame,at),`execution ${id} list field ${at}`);
   if((frame[16]&11)===10&&u32(frame,60)&&symbols.PM32_BYTES!==undefined){
    const stateId=u32(frame,60),state=all.get('VC').get(stateId);
    if(!state){problems.push(`execution ${id} holds missing sort state ${stateId}`);continue;}
    const rows=vector(stateId),bytes=Uint8Array.from(rows.flatMap(r=>[...r]));
    // A failed initial resize leaves an empty, but owned, state vector.
    if(bytes.length&&bytes.length!==symbols.PM32_BYTES)problems.push(`sort state ${stateId} has an invalid length`);
    if(bytes.length===symbols.PM32_BYTES)for(const at of [0,4,8]){
     const child=u32(bytes,at);if(child&&!all.get('VC').has(child))problems.push(`sort state ${stateId} holds missing vector ${child}`);
    }
   }
  }
  if(symbols.X32_CODE_ERROR_NAME!==undefined)sv(u32(s,symbols.X32_CODE_ERROR_NAME-0xc000),`execution ${id} missing function name`);
  for(const at of [0x40,0x44,0x48,0x4c])if(u32(s,at)){if(suspended.has(id))sv(u32(s,at),`suspended execution ${id} transient ${at}`);else problems.push(`execution ${id} retains transient field ${at}`);}
 }
 const evalDepth=symbols.EX32_DEPTH===undefined?0:u32(memory.peekCpu(symbols.EX32_DEPTH,4))+destructors.reduce((n,d)=>n+u32(d.read(symbols.EX32_DEPTH,4)),0);
 if(symbols.EX32_DEPTH!==undefined&&evalDepth!==evalFrames+destructors.length)problems.push('Machine eval count disagrees with retained execution frames');
 for(const {id,state:s} of compilers){if(symbols.CC41_WARNING!==undefined){sv(u32(s,symbols.CC41_WARNING-0xc000),`compiler ${id} warnings`);for(const row of vector(u32(s,8)))sv(u32(row,28),`compiler ${id} scope warnings`);}if(symbols.CC40_HASH!==undefined){sv(u32(s,symbols.CC40_HASH-0xc000),`compiler ${id} hints hash`);sv(u32(s,symbols.CC40_SNAPSHOT-0xc000),`compiler ${id} hints snapshot`);for(const row of vector(u32(s,8))){sv(u32(row,16),`compiler ${id} scope hash`);sv(u32(row,20),`compiler ${id} scope snapshot`);}}if(symbols.CC32_PHASE_VALUE!==undefined)sv(u32(s,symbols.CC32_PHASE_VALUE-0xc000),`compiler ${id} phase reference`);unit(u32(s),`compiler ${id}`);buf(u32(s,0x10),`compiler ${id} source`);}
 // A zero-ref SV must still be on an active release queue (possibly in
 // a suspended callback). Merely counting zero owners must not hide a leak.
 const releasing=new Set();
 const releaseRoots=read=>{
  if(!symbols.V32_ACTIVE||!read(symbols.V32_ACTIVE,1)[0])return;
  const dropping=u32(read(symbols.V32_DROPPING,4));if(dropping)releasing.add(dropping);
  let id=u32(read(symbols.V32_PENDING,4));const seen=new Set();
  while(id){if(seen.has(id)){problems.push('SV release queue cycle');break;}seen.add(id);releasing.add(id);
   const b=all.get('V32').get(id)?.bytes;if(!b){problems.push(`Release queue holds missing SV ${id}`);break;}id=u32(b,24);
  }
 };
 releaseRoots((a,n)=>memory.peekCpu(a,n));for(const d of destructors)releaseRoots(d.read);
 for(const {id,bytes} of all.get('V32').values())if(!u32(bytes,4)&&!releasing.has(id))problems.push(`SV ${id} has zero references outside an active release queue`);
 for(const [type,owners] of Object.entries(counts))for(const {id,bytes} of all.get(type).values()){
  const actual=u32(bytes,type==='V32'?4:0),expected=owners.get(id)??0;
  if(actual!==expected)problems.push(`${type} ${id}: refcount ${actual}, counted owners ${expected}`);
 }
 return {...view,problems,counts};
}
