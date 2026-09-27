// Read the CPU-produced ABI 9 records. This observer never allocates or releases SVs.
import { inspectResult as inspectM2 } from './m2-inspect.mjs';
const decoder=new TextDecoder();
export function inspectResult(r){
 const o=inspectM2(r),s=r.symbols,m=r.memory,w=a=>m[a]|m[a+1]<<8;
 const sv=(id,a)=>({id,tag:m[a],bank:m[a+1],address:w(a+2),length:w(a+4),integer:(w(a+2)<<16)>>16,
  refcount:id>256?w(a+6):null,temporaryConstant:id>0&&id<=256&&!!(m[a+6]&1),booleanConstant:id>0&&id<=256&&!!(m[a+6]&2),bytes:m[a]===2?[...m.slice(w(a+2),w(a+2)+w(a+4))]:[]});
 const undef=sv(0,s.SHARED_UNDEF);
 const dynamicSVs=(s.ABI_VERSION>=18 && !w(s.POOL_FREE_HEAD) && !w(s.POOL_LIVE))?[]:Array.from({length:s.POOL_CAPACITY},(_,i)=>sv(257+i,s.POOL_BASE+i*8)).filter(v=>v.tag!==255);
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
