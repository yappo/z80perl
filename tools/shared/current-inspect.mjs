// Inspect current CPU-produced records. These readers never execute Perl semantics.
const decoder=new TextDecoder();

// Observations of Z80-produced records; no source parsing. Works in Node and browsers.

function readRecords(r) {
  const s = r.symbols, m = r.memory, word = a => m[a] | (m[a + 1] << 8);
  const opCount = word(s.IMAGE_OP_COUNT), svCount = word(s.IMAGE_SV_COUNT);
  const ops = Array.from({ length: Math.min(opCount, s.OP_CAPACITY) }, (_, i) => {
    const a = s.OP_BASE + i * s.OP_SIZE;
    return { id: i + 1, kind: m[a], handler: word(a + 2), next: word(a + 4),
      child: word(a + 6), sibling: word(a + 8), operand: word(a + 10), line: word(a + 12) };
  });
  const svs = Array.from({ length: Math.min(svCount, s.SV_CAPACITY) }, (_, i) => {
    const a = s.SV_BASE + i * s.SV_SIZE, address = word(a + 2), length = word(a + 4);
    return { id: i + 1, tag: m[a], bank: m[a + 1], address, length,
      bytes: [...m.slice(address, address + length)] };
  });
  return { stdout: decoder.decode(r.stdout), stderr: decoder.decode(r.stderr),
    termination: r.termination, exitCode: r.exitCode, fault: r.fault,
    tstates: r.state.tstates, phases: r.phases, trace: r.trace,
    traceCount: r.traceCount, traceTruncated: r.traceTruncated,
    probeCount: r.probeCount, probesTruncated: r.probeCount > r.probes.length,
    tokens: r.probes.filter(p => p.port === s.PORT_TOKEN).map(p => ({ tstates: p.tstates,
      ...p.fields, lexeme: decoder.decode(r.source.subarray(p.fields.offset, p.fields.endAddress - s.SOURCE_BASE)) })),
    reductions: r.probes.filter(p => p.port === s.PORT_REDUCE),
    entry: word(s.IMAGE_ENTRY), root: word(s.ROOT_PRINT), opCount, svCount, ops, svs,
    constantBytes: word(s.CONST_PTR) - s.CONST_BASE,
    parserHighWaterBytes: word(s.PARSER_HIGH_WATER) ? word(s.PARSER_HIGH_WATER) - s.PARSER_BASE : null,
    valueHighWaterBytes: r.phases.some(p => p.phase === 2) ? word(s.VALUE_HIGH_WATER) - s.VALUE_BASE : null,
    cpuHighWaterBytes: r.minSp === null ? null : s.CPU_STACK_TOP - r.minSp };
}

// Scalar slots and their owners.
function readScalarOwners(r){
 const o=readRecords(r),s=r.symbols,m=r.memory,w=a=>m[a]|m[a+1]<<8;
 const sv=(id,a)=>({id,tag:m[a],bank:m[a+1],address:w(a+2),length:w(a+4),integer:(w(a+2)<<16)>>16,
  refcount:id>256?w(a+6):null,temporaryConstant:id>0&&id<=256&&!!(m[a+6]&1),booleanConstant:id>0&&id<=256&&!!(m[a+6]&2),bytes:m[a]===2?[...m.slice(w(a+2),w(a+2)+w(a+4))]:[]});
 const undef=sv(0,s.SHARED_UNDEF);
 const dynamicSVs=(!r.phases.some(p=>p.phase===2))?[]:Array.from({length:s.POOL_CAPACITY},(_,i)=>sv(257+i,s.POOL_BASE+i*8)).filter(v=>v.tag!==255);
 const value=id=>id===0?undef:dynamicSVs.find(v=>v.id===id)??{id,tag:255,refcount:0};
 const names=Array.from({length:Math.min(w(s.NAME_COUNT),s.NAME_CAPACITY)},(_,i)=>{
  const a=s.NAME_BASE+i*8;return{id:i+1,name:'$'+decoder.decode(m.slice(w(a),w(a)+w(a+2)))};});
 const pads=Array.from({length:Math.min(w(s.PAD_COUNT),s.PAD_CAPACITY)},(_,i)=>{
  const a=s.PAD_BASE+i*8,id=w(a+4);return{bindingId:257+i,nameId:w(a),name:names[w(a)-1]?.name,scope:w(a+2),
   visible:!!m[a+6],bound:id!==0,value:value(id)};});
 const globals=Array.from({length:Math.min(w(s.GLOBAL_COUNT),s.GLOBAL_CAPACITY)},(_,i)=>{
  const a=s.GLOBAL_BASE+i*8,id=w(a+2);return{bindingId:385+i,nameId:w(a),name:names[w(a)-1]?.name,materialized:id!==0,value:value(id)};});
 const bindings=new Set([...pads,...globals].map(p=>p.value.id));
 const temporaries=dynamicSVs.filter(v=>!bindings.has(v.id));
 return{...o,ops:o.ops.map(op=>({...op,...(op.kind===s.OP_COND_EXPR?{trueNext:op.next,falseNext:op.operand}:{})})),
  svs:o.svs.map((_,i)=>sv(i+1,s.SV_BASE+i*8)),names,pads,globals,undef,dynamicSVs,temporaries,
  pool:{capacity:s.POOL_CAPACITY,live:w(s.POOL_LIVE),free:s.POOL_CAPACITY-w(s.POOL_LIVE),highWater:w(s.POOL_HIGH_WATER),freeHead:w(s.POOL_FREE_HEAD)},
  scopeBytes:r.phases.some(p=>p.phase===1)?w(s.SCOPE_SP)-s.SCOPE_BASE:null,
  scopeHighWaterBytes:r.phases.some(p=>p.phase===1)?w(s.SCOPE_HIGH_WATER)-s.SCOPE_BASE:null};
}

function readHeap(r){
 const o=readScalarOwners(r),s=r.symbols,m=r.memory,w=a=>m[a]|m[a+1]<<8,blocks=[];
 for(let a=s.HEAP_BASE;r.phases.some(p=>p.phase===2) && a<s.HEAP_END;){
  const size=w(a);if(size<4||a+size>s.HEAP_END)break;
  blocks.push({address:a,payload:a+4,size,refcount:w(a+2)});a+=size;
 }
 return {...o,heap:{capacity:s.HEAP_CAPACITY,used:w(s.HEAP_USED),highWater:w(s.HEAP_HIGH_WATER),live:w(s.HEAP_LIVE),blocks}};
}

// Observe CPU-produced frames, binding saves and function definitions only.
function readCalls(r){
 const o=readHeap(r),s=r.symbols,m=r.memory,w=a=>m[a]|m[a+1]<<8;
 const functions=Array.from({length:Math.min(w(s.FUNC_COUNT),s.FUNC_CAPACITY)},(_,i)=>{
  const a=s.FUNC_BASE+i*8,nameId=w(a);return{id:i+1,nameId,name:o.names[nameId-1]?.name.slice(1),entry:w(a+2),root:w(a+4),unit:w(a+6)};
 });
 const frames=[];
 for(let a=s.CALL_BASE;a<w(s.CALL_SP)&&a<s.CALL_END;a+=s.CALL_FRAME){
  const functionId=w(a+8);frames.push({address:a,functionId,name:functions[functionId-1]?.name,returnOp:w(a),callerValueFloor:w(a+2),savedScope:w(a+4),savedPads:w(a+6),lastValue:w(a+10),context:m[a+12]?'scalar':'void',unspecified:!!m[a+13],callOp:w(a+14)});
 }
 const savedPads=[];
 for(let a=s.PAD_SAVE_BASE;a<w(s.PAD_SAVE_SP)&&a<s.PAD_SAVE_END;a+=4){
  const cell=w(a);savedPads.push({address:a,bindingId:257+(cell-s.PAD_BASE-4)/8,svId:w(a+2)});
 }
 const boolean=v=>({...v,booleanFalse:v.tag===1&&!!(v.bank&1)});
 return {...o,ops:o.ops.map(op=>({...op,flags:m[s.OP_BASE+(op.id-1)*s.OP_SIZE+1]})),
  svs:o.svs.map(boolean),dynamicSVs:o.dynamicSVs.map(boolean),temporaries:o.temporaries.map(boolean),
  pads:o.pads.map((p,i)=>({...p,unit:m[s.PAD_BASE+i*8+7],value:boolean(p.value)})),globals:o.globals.map(g=>({...g,value:boolean(g.value)})),
  functions,calls:{capacity:s.CALL_CAPACITY,depth:frames.length,highWaterBytes:w(s.CALL_HIGH_WATER)-s.CALL_BASE,frames,valueFloor:w(s.VALUE_FLOOR),
   padBytes:w(s.PAD_SAVE_SP)-s.PAD_SAVE_BASE,padHighWaterBytes:w(s.PAD_SAVE_HIGH_WATER)-s.PAD_SAVE_BASE,savedPads}};
}

function readClosures(r){
 const o=readCalls(r),s=r.symbols,m=r.memory,w=a=>m[a]|m[a+1]<<8;
 const units=Array.from({length:Math.min(w(s.UNIT_COUNT),s.UNIT_CAPACITY)},(_,i)=>{
  const a=s.UNIT_BASE+i*8;return{id:i+1,parent:m[a],anonymous:!!(m[a+1]&1),emptyPrototype:!!(m[a+1]&2),constantBody:!!(m[a+1]&4),constantSV:!r.phases.some(p=>p.phase===2)&&(m[a+1]&4)?w(a+6):null,entry:w(a+2),root:w(a+4),code:r.phases.some(p=>p.phase===2)?w(a+6):0,name:o.functions.find(f=>f.unit===i+1)?.name};
 });
 const templates=Array.from({length:Math.min(w(s.CAPTURE_COUNT),s.CAPTURE_CAPACITY)},(_,i)=>({unit:w(s.CAPTURE_BASE+i*4),bindingId:w(s.CAPTURE_BASE+i*4+2)}));
 const seeds=Array.from({length:o.pads.length},(_,i)=>({bindingId:257+i,svId:w(s.SEED_BASE+i*2)})).filter(p=>p.svId);
 const frames=o.calls.frames.map(f=>{const code=w(f.address+8),unit=w(code);return {...f,code,unit,functionId:o.functions.find(f=>f.unit===unit)?.id??0,name:units[unit-1]?.name??`anonymous #${unit}`};});
 const pointers=new Set([...units.map(u=>u.code),...frames.map(f=>f.code),...o.dynamicSVs.filter(v=>v.tag===3).map(v=>v.address)].filter(Boolean));
 const codes=[...pointers].sort((a,b)=>a-b).filter(a=>o.heap.blocks.some(b=>b.payload===a&&b.refcount)).map(a=>{
  const unit=w(a),count=Math.min(w(a+2),s.CAPTURE_CAPACITY);return {address:a,unit,anonymous:units[unit-1]?.anonymous,name:units[unit-1]?.name,
   entry:units[unit-1]?.entry,root:units[unit-1]?.root,refcount:w(a-2),size:w(a-4),captures:Array.from({length:count},(_,i)=>({bindingId:w(a+4+i*4),svId:w(a+6+i*4)}))};
 });
 return {...o,calls:{...o.calls,frames},units,templates,seeds,codes,codePool:{live:w(s.CODE_LIVE),highWater:w(s.CODE_HIGH_WATER)}};
}

function readExpressions(r){const o=readClosures(r),s=r.symbols;return {...o,ops:o.ops.map(op=>({...op,...([s.OP_AND,s.OP_OR,s.OP_DOR,s.OP_SELECT].includes(op.kind)?{evaluateNext:op.next,alternateNext:op.operand}:{})}))};}

function readContainers(r){
 const o=readExpressions(r),s=r.symbols,m=r.memory,w=a=>m[a]|m[a+1]<<8;
 const names=o.names.map((n,i)=>({...n,sigil:m[s.NAME_BASE+i*8+7]?'@':'$',name:(m[s.NAME_BASE+i*8+7]?'@':'$')+n.name.slice(1)}));
 const arrays=o.dynamicSVs.filter(v=>v.tag===4).map(v=>({...v,elements:Array.from({length:Math.min(v.length,2046)},(_,i)=>w(v.address+i*2))}));
 const loopDepth=Math.max(0,Math.min(s.LOOP_CAPACITY,(w(s.LOOP_SP)-s.LOOP_BASE)/s.LOOP_FRAME));
 const loops={depth:loopDepth,highWaterBytes:Math.max(0,w(s.LOOP_HIGH_WATER)-s.LOOP_BASE),capacity:s.LOOP_CAPACITY,
 frames:Array.from({length:loopDepth},(_,i)=>{const a=s.LOOP_BASE+i*s.LOOP_FRAME;return {address:a,entry:w(a),scopeFloor:w(a+2),valueFloor:w(a+4),markFloor:m[a+6],flags:m[a+7],bindingId:w(a+8),savedValue:w(a+10),listId:w(a+12),index:w(a+14),callFloor:w(a+16),body:w(a+18),next:w(a+20),exit:w(a+22)};})};
 const bindingValue=v=>v.id>0&&v.id<=256?o.svs.find(c=>c.id===v.id)??v:v;
 const argumentsId=w(s.ARG_CURRENT),aliases=o.dynamicSVs.filter(v=>v.tag===5).map(v=>({...v,arrayId:v.address,index:(v.length<<16)>>16}));
 const frames=o.calls.frames.map(f=>({...f,context:["void","scalar","list"][m[f.address+12]],savedArguments:w(f.address+16)}));
 return {...o,heap:r.phases.some(p=>p.phase===2||p.phase===3)?{...o.heap,initialized:true}:{...o.heap,initialized:false,blocks:[]},loops,argumentsId,aliases,calls:{...o.calls,frames},names,pads:o.pads.map(p=>({...p,name:names[p.nameId-1]?.name,value:bindingValue(p.value)})),globals:o.globals.map(p=>({...p,name:names[p.nameId-1]?.name,value:bindingValue(p.value)})),arrays,
  marks:{depth:m[s.MARK_COUNT],highWater:m[s.MARK_HIGH_WATER],capacity:s.MARK_CAPACITY,values:Array.from({length:Math.min(m[s.MARK_COUNT],s.MARK_CAPACITY)},(_,i)=>w(s.MARK_BASE+i*2))},
  ops:o.ops.map(op=>({...op,reserved:w(s.OP_BASE+(op.id-1)*16+14),...(op.kind===s.OP_COND_EXPR&&(op.flags&8)?{trueNext:op.operand,falseNext:op.next}:{}),context:[30,34].includes(op.kind)?['scalar','void','inherited','list','inherited-list-or-void'][op.flags]:op.flags&32?'inherited':op.flags&64?'list':'scalar'}))};
}

export function inspectResult(r){
 const o=readContainers(r),s=r.symbols,m=r.memory,w=a=>m[a]|m[a+1]<<8;
 const names=o.names.map((n,i)=>({...n,sigil:['$','@','%'][m[s.NAME_BASE+i*8+7]],name:['$','@','%'][m[s.NAME_BASE+i*8+7]]+n.name.slice(1)}));
 const hashes=o.dynamicSVs.filter(v=>v.tag===6).map(v=>({...v,count:v.length/2,entries:Array.from({length:Math.min(v.length/2,1023)},(_,i)=>({keyId:w(v.address+i*4),valueId:w(v.address+i*4+2)}))}));
 const hashAliases=o.dynamicSVs.filter(v=>v.tag===7).map(v=>({...v,hashId:v.address,keyId:v.length}));
 const loops={...o.loops,frames:o.loops.frames.map(f=>({...f,exit:(f.flags&8)?w(s.OP_BASE+(f.next-1)*s.OP_SIZE+4):f.exit,listOperator:!!(f.flags&8),operator:(f.flags&8)?["map","grep","sort"][f.flags&3]:null,extraOwner:(f.flags&8)?w(f.address+24):0,blockResult:(f.flags&8)?w(f.address+28):0,savedFloor:(f.flags&8)?w(f.address+26):null,sortCursor:(f.flags&8)?w(f.address+30):null}))};
 return {...o,loops,names,hashes,hashAliases,compileAllocation:{
  opSlots:o.opCount,liveOps:o.ops.filter(op=>op.kind!==0).length,
  staticSVSlots:o.svCount,liveStaticSVs:o.svs.filter(v=>v.tag!==255).length,
  constantPeakBytes:Math.max(w(s.GC_CONST_PEAK),w(s.CONST_PTR),s.CONST_BASE)-s.CONST_BASE,
  constantBytes:o.constantBytes},substrAliases:o.dynamicSVs.filter(v=>v.tag===9).map(v=>({...v,targetId:w(v.address),offset:(w(v.address+2)<<16)>>16,sliceLength:(w(v.address+4)<<16)>>16,arity:w(v.address+6),cacheId:v.length,negativeOffset:!!(v.bank&1)})),references:o.dynamicSVs.filter(v=>v.tag===8).map(v=>({...v,referentId:v.address})),pads:o.pads.map(p=>({...p,name:names[p.nameId-1]?.name})),globals:o.globals.map(p=>({...p,name:names[p.nameId-1]?.name}))};
}
