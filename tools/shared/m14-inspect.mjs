import {inspectResult as inspectM13} from './m13-inspect.mjs';
export function inspectResult(r){
 const o=inspectM13(r),s=r.symbols,m=r.memory,w=a=>m[a]|m[a+1]<<8;
 const names=o.names.map((n,i)=>({...n,sigil:m[s.NAME_BASE+i*8+7]?'@':'$',name:(m[s.NAME_BASE+i*8+7]?'@':'$')+n.name.slice(1)}));
 const arrays=o.dynamicSVs.filter(v=>v.tag===4).map(v=>({...v,elements:Array.from({length:Math.min(v.length,2046)},(_,i)=>w(v.address+i*2))}));
 return {...o,names,pads:o.pads.map(p=>({...p,name:names[p.nameId-1]?.name})),globals:o.globals.map(p=>({...p,name:names[p.nameId-1]?.name})),arrays,
  marks:{depth:m[s.MARK_COUNT],highWater:m[s.MARK_HIGH_WATER],capacity:s.MARK_CAPACITY,values:Array.from({length:Math.min(m[s.MARK_COUNT],s.MARK_CAPACITY)},(_,i)=>w(s.MARK_BASE+i*2))},
  ops:o.ops.map(op=>({...op,context:op.flags&64?'list':'scalar'}))};
}
