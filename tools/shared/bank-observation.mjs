import {readDirectoryHeader,lookupDirectory} from './bank-directory.mjs';
// Bounded, read-only display of ABI 54. A CPU pause can interrupt a four-byte
// publication, so missing/partial records are observations, not VM corruption
// verdicts. The strict ownership checker remains in bank-inspect.mjs.
export const u16=(b,p=0)=>b[p]+b[p+1]*256;
export const u32=(b,p=0)=>new DataView(b.buffer,b.byteOffset,b.byteLength).getUint32(p,true);
const pointer=(b,p=0)=>({page:u16(b,p),offset:u16(b,p+2)});
const sizes={U32:128,FN32:64,T32:64};
const spaces=['U32','O32','V32','VC','BF','B32','FN32','T32','X32','CC32'];
const text=b=>new TextDecoder().decode(b);

// Observation only: never feed host numeric conversions back to execution.
// JSON stores exact 64-bit integers as decimal strings, not JS Numbers.
export function numericValue(bytes) {
  const tag=bytes[0];
  if(tag<15||tag>17)return null;
  const data=new DataView(bytes.buffer,bytes.byteOffset,bytes.byteLength);
  const hex=Array.from(bytes.slice(8,16),n=>n.toString(16).padStart(2,'0')).join('');
  const number=tag===17?data.getFloat64(8,true):null;
  const text=tag===15?data.getBigInt64(8,true).toString():tag===16?data.getBigUint64(8,true).toString():Object.is(number,-0)?'-0':String(number);
  return {kind:['IV64','UV64','NV'][tag-15],text,hex};
}

export function createDisplayReader(memory,symbols,{maxBytes=262144,maxSteps=8192,maxRows=256}={}) {
  for(const n of [maxBytes,maxSteps,maxRows])if(!Number.isSafeInteger(n)||n<1)throw Error('Invalid observation budget');
  let bytesRead=0,steps=0;const issues=new Set(),cache=new Map();
  const ram=memory.profile.ranges.find(r=>r.kind==='ram'&&r.first===0)?.count??0;
  function read(page,offset,length){
    if(steps>=maxSteps||bytesRead+length>maxBytes)throw Error('Observation budget reached');
    steps++;
    if(!Number.isInteger(page)||page<17||page>=ram||offset<0||offset+length>4096)throw Error('Unpublished or invalid physical position');
    bytesRead+=length;return memory.peekPhysical(page,offset,length);
  }
  const resident=(address,length)=>memory.peekPhysical(14,address&4095,length);
  function attempt(fn,fallback=null){try{return fn();}catch(e){issues.add(e.message);return fallback;}}
  function record(space,id){return attempt(()=>{
    if(!spaces.includes(space)||!Number.isInteger(id)||id<1||id>0xffffffff)throw Error('Unpublished or invalid managed ID');
    const key=space+':'+id;if(cache.has(key))return cache.get(key);
    let p;
    try{p=lookupDirectory(read,pointer(resident(symbols[space+'_NAMESPACE'],4)),id);}
    catch(e){if(e.message.startsWith('Missing directory entry'))throw Error('Managed ID is not published');throw e;}
    const r={id,...p,bytes:read(p.page,p.offset,sizes[space]??32)};cache.set(key,r);return r;
  });}
  function scan(space){const rows=[],seen=new Set();let complete=true;
    attempt(()=>{function walk(p,depth,key){
      if(p.page===65535)return;
      if(depth===4){if(rows.length>=maxRows)throw Error('Record display limit reached');
        const r={id:key,...p,bytes:read(p.page,p.offset,sizes[space]??32)};rows.push(r);cache.set(space+':'+key,r);return;}
      const identity=p.page*4096+p.offset;if(seen.has(identity))throw Error('Partial directory: repeated node');seen.add(identity);
      const b=read(p.page,p.offset,1024);
      for(let i=0;i<256;i++){const next=pointer(b,i*4);if(next.page===65535)continue;
        const id=key+i*2**((3-depth)*8);
        if(depth<3)walk(next,depth+1,id);
        else{if(rows.length>=maxRows)throw Error('Record display limit reached');
          const r={id,...next,bytes:read(next.page,next.offset,sizes[space]??32)};rows.push(r);cache.set(space+':'+id,r);}
      }
    }const header=readDirectoryHeader(read,pointer(resident(symbols[space+'_NAMESPACE'],4)));
    if(header)walk(header.child,header.depth,header.prefix);},false)===false&&(complete=false);
    return {rows,complete};
  }
  function buffer(id,start=0,count=160){return attempt(()=>{
    const r=record('BF',id);if(!r)throw Error('Buffer descriptor unavailable');
    const b=r.bytes,length=u32(b,4),capacity=u32(b,8),root=pointer(b,12);
    if(length>capacity||!Number.isSafeInteger(start)||start<0||start>length||!Number.isSafeInteger(count)||count<0||count>maxBytes)throw Error('Partial buffer descriptor or invalid display range');
    const n=Math.min(count,length-start),out=new Uint8Array(n);
    for(let at=0;at<n;){let p=root;const pos=start+at;
      if(!(b[20]&1))p=lookupDirectory(read,root,Math.floor(pos/4096));
      const offset=p.offset+((b[20]&1)?pos:pos%4096),chunk=Math.min(n-at,4096-offset);
      if(chunk<1)throw Error('Partial buffer page');out.set(read(p.page,offset,chunk),at);at+=chunk;
    }
    return {id,length,capacity,bytes:out,truncated:start+n<length};
  });}
  function vector(id,firstSlot=0){if(!id)return {id:0,length:0,capacity:0,width:0,rows:[],truncated:false};return attempt(()=>{
    const r=record('VC',id);if(!r)throw Error('Vector unavailable');
    const b=r.bytes,length=u32(b),capacity=u32(b,4),width=u16(b,12),bufferId=u32(b,8);
    if(![1,2,4,8,16,32,64].includes(width)||length>capacity)throw Error('Partial vector descriptor');
    const n=Math.min(length,maxRows),start=Math.min(firstSlot,length-n);
    const data=n?buffer(bufferId,start*width,n*width):{bytes:new Uint8Array()};
    if(!data||data.bytes.length!==n*width)throw Error('Partial vector buffer');
    return {id,length,capacity,width,bufferId,rows:Array.from({length:n},(_,i)=>[...data.bytes.slice(i*width,(i+1)*width)]),truncated:n<length};
  });}
  return {record,scan,buffer,vector,resident,read,attempt,issues,
    stats:()=>({bytesRead,steps,maxBytes,maxSteps,maxRows})};
}

const codeIndexes=new WeakMap();
function codeIndex(table){
  if(!table)return [];
  // Standalone observers may receive mutable test or tool images. Only retain
  // indexes for tables whose addresses cannot change after indexing.
  let entries=Object.isFrozen(table)?codeIndexes.get(table):null;
  if(!entries){
    entries=Object.entries(table).sort((a,b)=>a[1]-b[1]);
    if(Object.isFrozen(table))codeIndexes.set(table,entries);
  }
  return entries;
}
export function locateCode(image,memory,address){
  const physical=memory.locate(address);
  const section=image.placements.find(s=>physical.page>=s.firstPage&&physical.page<s.firstPage+(s.pageCount??2));
  if(!section)return {address,...physical,symbol:null};
  const local=section.origin+(physical.page-section.firstPage)*4096+physical.offset;
  const kernel=image.kernel.sections.find(s=>s.firstPage===section.firstPage);
  const residentKernel=section.section==='resident'&&kernel&&local>=kernel.codeOrigin;
  const table=section.section==='resident'&&!residentKernel?image.symbols:kernel?.codeSymbols;
  // Labels retain emission order. If a data-end marker and the next routine
  // share an address, use the later declaration: it names the actual entry.
  const entries=codeIndex(table),end=Math.min(local,section.origin+section.bytes-1);
  let low=0,high=entries.length;
  while(low<high){const middle=(low+high)>>>1;if(entries[middle][1]<=end)low=middle+1;else high=middle;}
  const match=low&&entries[low-1][1]>=section.origin?entries[low-1]:null;
  return {address,...physical,section:section.section,symbol:match?.[0]??null,displacement:match?local-match[1]:null};
}

export function observeBank(machine,image,{unitId=null,followOp=false,raw=null,activeOnly=false,treeOnly=false,...limits}={}){
  const s=image.kernel.symbols,memory=machine.memory,state=machine.cpu.getState();
  const view=createDisplayReader(memory,s,limits),{record,buffer,vector,resident,attempt}=view;
  const root=name=>u32(resident(s[name],4));
  const initialized=machine.phases.length>0;
  const roots=initialized?Object.fromEntries(['M32_UNIT','M32_COMPILER','M32_EXECUTION','M32_GLOBAL','M32_STASH','M32_FRAMES'].map(n=>[n,root(n)])):{};
  function context(space,id){if(!id)return null;const r=record(space,id);return r?attempt(()=>({id,page:u16(r.bytes),bytes:view.read(u16(r.bytes),0,4096)})):null;}
  const x=initialized?context('X32',roots.M32_EXECUTION):null;
  function readOp(id,unit){const r=record('O32',id);if(!r)return null;const b=r.bytes,loc=u32(b,20)?record('T32',u32(b,20)):null;
    return {id:r.id,page:r.page,offset:r.offset,kind:u16(b),flags:u16(b,2),next:u32(b,4),child:u32(b,8),sibling:u32(b,12),operand:u32(b,16),location:u32(b,20),aux:u32(b,24),ownerSlot:u32(b,28),unit,line:loc?u32(loc.bytes,4):null,sourceOffset:loc?u32(loc.bytes,8):null,lineDirected:!!(loc&&s.CC59_LINE_ACTIVE!==undefined&&loc.bytes[40])};}
  const parsing=machine.phase===1||machine.phase===2;
  const activeOp=!parsing&&x&&u32(x.bytes,8)?readOp(u32(x.bytes,8),u32(x.bytes)):null;
  const following=followOp&&unitId==null;
  const focus=following?activeOp:null;
  const selectedId=unitId??activeOp?.unit??roots.M32_UNIT;
  if(activeOnly){
    const unit=selectedId && record('U32',selectedId);
    const name=unit && buffer(u32(unit.bytes,28));
    const c=parsing && context('CC32',roots.M32_COMPILER);
    const compiler=c?{position:u32(c.bytes,20),line:u32(c.bytes,24),length:u32(c.bytes,32),state:u16(c.bytes,50)}:null;
    return {activeOp,compiler,selectedUnit:name?{id:selectedId,name:text(name.bytes)}:null,
      pc:locateCode(image,memory,state.registers.pc)};
  }
  const sourceUnitId=parsing?roots.M32_UNIT:activeOp?.unit;
  const generatedSource=!treeOnly&&sourceUnitId?attempt(()=>{
    const unit=record('U32',sourceUnitId);if(!unit||!(unit.bytes[40]&6))return null;
    const name=buffer(u32(unit.bytes,28)),data=buffer(u32(unit.bytes,24),0,65536);
    return name&&data?{unit:sourceUnitId,origin:unit.bytes[40]&4?'file':'eval',name:text(name.bytes),text:text(data.bytes),length:data.length,truncated:data.truncated}:null;
  }):null;
  const selectedRecord=initialized&&selectedId?record('U32',selectedId):null;
  const ops=[];
  let latestCompiledOp=null;
  if(selectedRecord){
    const tail=following&&parsing;
    const maxRows=view.stats().maxRows;
    const vectorId=u32(selectedRecord.bytes,4);
    let start=0;
    if(tail)start=Infinity;
    else if(focus)start=Math.max(0,focus.ownerSlot-Math.floor(maxRows/2));
    // New OPs are appended in creation order. Read newest first so that a
    // partially initialized or folded-away OP does not hide its predecessor.
    while(true){
      const owned=vector(vectorId,start);
      if(!owned)break;
      const rows=owned.rows,first=Math.min(start,owned.length-rows.length);
      if(owned.truncated)view.issues.add('OP display limit reached');
      for(let i=0;i<rows.length;i++){
        const index=tail?rows.length-1-i:i;
        const id=u32(Uint8Array.from(rows[index]));
        if(!id)continue;
        const op=readOp(id,selectedId);
        if(!op)continue;
        if(tail&&(!op.kind||op.ownerSlot!==first+index))continue;
        if(tail&&!latestCompiledOp)latestCompiledOp=op;
        ops.push(op);
      }
      if(!tail||latestCompiledOp||!first)break;
      start=Math.max(0,first-maxRows);
    }
    if(tail)ops.reverse();
  }
  if(focus&&!ops.some(o=>o.id===focus.id)){
    if(ops.length>=view.stats().maxRows)ops.pop();
    ops.push(focus);
  }
  if(treeOnly){
    const b=selectedRecord?.bytes;
    const name=b&&buffer(u32(b,28));
    return {activeOp,latestCompiledOp,ops,selectedUnit:b?{id:selectedId,root:u32(b,36),name:name?text(name.bytes):null}:null};
  }
  const modulePage=initialized&&s.M32_MODULE_PAGE!==undefined?u16(resident(s.M32_MODULE_PAGE,2)):0;
  const modules=modulePage?attempt(()=>{const b=view.read(modulePage,0,48),catalogueId=u32(b),r=record('V32',catalogueId),v=r?vector(u32(r.bytes,8)):null;return {page:modulePage,catalogueId,frames:vector(u32(b,4)),resultId:u32(b,12),error:b[17],diagnosticWritten:!!b[18],entries:(v?.rows??[]).map(row=>{const x=Uint8Array.from(row),name=buffer(u32(x)),sv=record('V32',u32(x,4)),source=sv?buffer(u32(sv.bytes,8)):null;return {name:name?text(name.bytes):'?',sourceId:sv?u32(sv.bytes,8):null,length:source?.length??null};}),truncated:v?.truncated??false};}):null;
  const units=[];let selectedUnit=null,values=[],functions=[],namespaces=[],buffers=[],vectors=[],execution=null,compiler=null;
  if(initialized){
    const scanned=view.scan('U32');
    for(const r of scanned.rows){const b=r.bytes,name=buffer(u32(b,28));units.push({id:r.id,page:r.page,offset:r.offset,refcount:u32(b),name:name?text(name.bytes):'?',nameBufferId:u32(b,28),entry:u32(b,32),root:u32(b,36),sourceId:u32(b,24),padLayout:u32(b,48),packageRegistry:u32(b,52),anonymousPrototypes:u32(b,60)});}
    const id=selectedId,unit=selectedRecord;selectedUnit=units.find(u=>u.id===id)??null;
    if(!selectedUnit&&unit){const b=unit.bytes,name=buffer(u32(b,28));selectedUnit={id,entry:u32(b,32),root:u32(b,36),name:name?text(name.bytes):'?'};}
    const c=context('CC32',roots.M32_COMPILER);
    if(x){const b=x.bytes,svList=id=>{const r=record('V32',id);return r?vector(u32(r.bytes,8)):null;};
      execution={id:x.id,page:x.page,unit:u32(b),currentOp:u32(b,8),nextOp:u32(b,12),busy:b[20],error:b[22],pad:u32(b,0x80),global:u32(b,0x84),arguments:u32(b,0x198),cv:u32(b,0x194),
        languagePhase:b[0x844],evalDepth:u32(b,0x830),moduleRequest:u32(b,0x810),moduleMode:!!b[0x814],values:svList(u32(b,4)),calls:vector(u32(b,0x190)),loops:vector(u32(b,0x2a8)),locals:vector(u32(b,s.X32_LOCALS-0xc000)),scopes:vector(u32(b,0x88)),marks:vector(u32(b,0xa0))};
      execution.sorts=(execution.loops?.rows??[]).flatMap(row=>{
        const frame=Uint8Array.from(row),stateId=u32(frame,60);
        if((frame[16]&11)!==10||!stateId||s.PM32_BYTES===undefined)return [];
        const state=vector(stateId),bytes=state?Uint8Array.from(state.rows.flat()):null;
        if(!bytes||bytes.length!==s.PM32_BYTES)return [{stateId,partial:true}];
        return [{stateId,partial:false,continuation:bytes[s.PM32_CONTINUE-s.PM32_ARRAY_A],firstVector:u32(bytes),secondVector:u32(bytes,4),mergeStack:u32(bytes,8),elements:u32(bytes,16)}];
      });
    }
    if(c){const b=c.bytes;
      const parser=attempt(()=>{
        if(s.PS32_SPILLED!==undefined&&!b[s.PS32_SPILLED-0xc000]){
          const length=u32(b,s.PS32_CACHE-0xc000);
          if(length>16)throw Error('Parser inline state is being published');
          const n=Math.min(length,view.stats().maxRows),start=s.PS32_INLINE-0xc000;
          return {id:u32(b,4),length,capacity:16,width:32,bufferId:0,storage:'compiler-page',rows:Array.from({length:n},(_,i)=>[...b.slice(start+i*32,start+(i+1)*32)]),truncated:n<length};
        }
        return vector(u32(b,4));
      });
      compiler={id:c.id,page:c.page,unit:u32(b),lineDirected:s.CC59_LINE_ACTIVE!==undefined&&!!b[s.CC59_LINE_ACTIVE-0xc000],status:b[12],error:b[13],busy:b[14],source:u32(b,16),position:u32(b,20),line:u32(b,24),column:u32(b,28),length:u32(b,32),token:u32(b,36),state:u16(b,50),rule:u16(b,52),parser};}
    for(const space of spaces){const result=view.scan(space),rows=result.rows;
      namespaces.push({space,count:rows.length,recordBytes:rows.reduce((n,r)=>n+r.bytes.length,0),complete:result.complete});
      if(space==='BF')buffers=rows.map(r=>({id:r.id,length:u32(r.bytes,4),capacity:u32(r.bytes,8),pages:u32(r.bytes,16),small:!!(r.bytes[20]&1)}));
      if(space==='VC')vectors=rows.map(r=>({id:r.id,length:u32(r.bytes),capacity:u32(r.bytes,4),width:u16(r.bytes,12),bufferId:u32(r.bytes,8)}));
      if(space==='V32')values=rows.map(r=>{const b=r.bytes,tag=b[0],pv=[2,11].includes(tag)?buffer(u32(b,8),tag===11?0:u32(b,12),Math.min(u32(b,16),160)):null;
        return {id:r.id,page:r.page,offset:r.offset,tag,flags:b[1],refcount:u32(b,4),payload:u32(b,8),extra:u32(b,28),position:u32(b,12),length:u32(b,16),constantValueId:tag===3&&(b[1]&4)?u32(b,8):null,cachedPrototype:tag===3&&!!(b[1]&16),childPrototypes:tag===10?u32(b,28):0,nativeMethod:tag===3&&(b[1]&64)?([null,'UNIVERSAL::isa','UNIVERSAL::can','UNIVERSAL::VERSION','UNIVERSAL::DOES','Regexp::DESTROY','version::normal','version::numify','version::stringify','version::new','version::parse','utf8::is_utf8','utf8::valid','utf8::upgrade','utf8::downgrade','utf8::encode','utf8::decode','utf8::native_to_unicode','utf8::unicode_to_native','CORE::chr','CORE::ord','CORE::length','CORE::index','CORE::rindex','CORE::substr','builtin::blessed','builtin::refaddr','builtin::reftype','builtin::weaken','builtin::unweaken','builtin::is_weak','List::Util::bootstrap','PerlIO::get_layers','List::Util::first','Internals::V','Time::HiRes::time','Time::HiRes::gettimeofday','Time::HiRes::bootstrap','CORE::time','mro::get_linear_isa','mro::bootstrap'][u32(b,20)]??'unknown'):null,aliasKind:tag===9?(b[1]&16?'vec':'substr'):null,aux:u32(b,20),numeric:numericValue(b),iv:(u16(b,8)<<16)>>16,
          pendingRelease:u32(b,4)===0,classBufferId:u32(b,4)?u32(b,24):0,className:u32(b,4)&&u32(b,24)?attempt(()=>{const name=buffer(u32(b,24));return name?text(name.bytes):null;}):null,utf8:tag===2&&!!(b[3]&2),preview:pv?(tag===2&&!(b[3]&2)?String.fromCharCode(...pv.bytes):text(pv.bytes)):null,items:[3,4,6,10,12].includes(tag)&&!(tag===3&&(b[1]&4))?vector(u32(b,8)):null};});
      if(space==='FN32')functions=rows.map(r=>{const b=r.bytes,anonymous=!!(u32(b,24)&1),nameId=u32(b,4),name=anonymous&&!nameId?null:buffer(nameId);return {id:r.id,unit:u32(b),name:name?text(name.bytes):anonymous?'(anonymous)':'?',entry:u32(b,12),root:u32(b,16),flags:u32(b,24),padLayout:u32(b,44)};});
    }
  }
  const destructors=initialized&&s.DT35_ROOT!==undefined?attempt(()=>{
    const rows=[],seen=new Set();let d=resident(s.DT35_ROOT,128);
    while(u16(d)&&rows.length<view.stats().maxRows){
      const page=u16(d);if(seen.has(page))throw Error('Destructor snapshot cycle');seen.add(page);
      const saved=view.read(page,0,4096);
      rows.push({page,objectId:u32(d,4),classId:u32(d,8),argumentId:u32(d,16),
        suspendedUnit:u32(saved,s.M32_UNIT-0xe000),suspendedExecution:u32(saved,s.M32_EXECUTION-0xe000)});
      d=saved.slice(0xa00,0xa80);
    }
    if(u16(d))view.issues.add('Destructor display limit reached');return rows;
  }):[];
  const ramPages=memory.profile.ranges.find(r=>r.kind==='ram').count;
  const free=initialized?u16(resident(s.MM_FREE_COUNT,2)):null;
  let rawMemory=null;
  if(raw)rawMemory=attempt(()=>{
    if(raw.kind==='cpu')return {kind:'cpu',address:raw.address,bytes:[...memory.peekCpu(raw.address,Math.min(256,65536-raw.address))]};
    if(raw.kind==='physical')return {kind:'physical',page:raw.page,offset:raw.offset,bytes:[...memory.peekPhysical(raw.page,raw.offset,Math.min(256,4096-raw.offset))]};
    throw Error('Unknown raw memory view');
  });
  const regexPage=s.R36_ACTIVE_PAGE===undefined?0:u16(resident(s.R36_ACTIVE_PAGE,2));
  const regex=regexPage?attempt(()=>{const b=view.read(regexPage,0,160),mode=resident(s.R36_ACTIVE_MODE,1)[0];return mode===3?{page:regexPage,mode:'translate',position:u32(b,84),sourceLength:u32(b,8),program:null,arena:null}:{page:regexPage,mode:mode===1?'compile':'match',position:u32(b,12),sourceLength:u32(b,8),program:u32(b,16),arena:u32(b,128)};}):null;
  const valueKinds=['undef','IV','PV','CV','AV','AELEM','HV','HELEM','RV','SUBSTR','PAD','GLOB','REGEXP','CAPTURE','POS','IV64','UV64','NV','HINTS','HINTELEM','WARNINGS','ALAST','ERRNO','DBARG','IO','LINE','RECORD_SEPARATOR','AUTOFLUSH','STATUS','INTERPRETER_STATE'].map((kind,tag)=>{
    const rows=values.filter(v=>v.tag===tag);
    return {kind,count:rows.length,recordBytes:rows.length*32,
      logicalStringBytes:tag===2?rows.reduce((n,v)=>n+v.length,0):0,
      vectorUsedBytes:rows.reduce((n,v)=>n+(v.items?.length??0)*(v.items?.width??0),0),
      vectorCapacityBytes:rows.reduce((n,v)=>n+(v.items?.capacity??0)*(v.items?.width??0),0)};
  });
  return {initialized,roots,modules,destructors,regex,units,selectedUnit,activeOp,latestCompiledOp,generatedSource,ops,values,functions,namespaces,buffers,vectors,valueKinds,execution,compiler,
    issues:[...view.issues],observationBudget:view.stats(),rawMemory,
    pc:locateCode(image,memory,state.registers.pc),
    windows:memory.mapping.map((page,i)=>({address:i*4096,page,bytes:[...memory.peekPhysical(page,0,16)]})),
    capacity:{ramPages,ramBytes:ramPages*4096,reservedPages:17,freePages:free,dynamicPages:free!==null&&free<=ramPages-17?ramPages-17-free:null,
      residentBytes:image.placements.find(p=>p.section==='resident').bytes,codeBytes:image.kernel.bytes,tableBytes:image.parserTables.bytes}};
}
