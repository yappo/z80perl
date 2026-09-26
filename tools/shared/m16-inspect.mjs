import {inspectResult as inspectM13} from './m13-inspect.mjs';
export function inspectResult(r){
 const o=inspectM13(r),s=r.symbols,m=r.memory,w=a=>m[a]|m[a+1]<<8;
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
