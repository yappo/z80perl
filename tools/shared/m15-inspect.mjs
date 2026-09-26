import {inspectResult as inspectM13} from './m13-inspect.mjs';
export function inspectResult(r){
 const o=inspectM13(r),s=r.symbols,m=r.memory,w=a=>m[a]|m[a+1]<<8;
 const names=o.names.map((n,i)=>({...n,sigil:m[s.NAME_BASE+i*8+7]?'@':'$',name:(m[s.NAME_BASE+i*8+7]?'@':'$')+n.name.slice(1)}));
 const arrays=o.dynamicSVs.filter(v=>v.tag===4).map(v=>({...v,elements:Array.from({length:Math.min(v.length,2046)},(_,i)=>w(v.address+i*2))}));
 const argumentsId=w(s.ARG_CURRENT),aliases=o.dynamicSVs.filter(v=>v.tag===5).map(v=>({...v,arrayId:v.address,index:(v.length<<16)>>16}));
 const frames=o.calls.frames.map(f=>({...f,context:["void","scalar","list"][m[f.address+12]],savedArguments:w(f.address+16)}));
 return {...o,argumentsId,aliases,calls:{...o.calls,frames},names,pads:o.pads.map(p=>({...p,name:names[p.nameId-1]?.name})),globals:o.globals.map(p=>({...p,name:names[p.nameId-1]?.name})),arrays,
  marks:{depth:m[s.MARK_COUNT],highWater:m[s.MARK_HIGH_WATER],capacity:s.MARK_CAPACITY,values:Array.from({length:Math.min(m[s.MARK_COUNT],s.MARK_CAPACITY)},(_,i)=>w(s.MARK_BASE+i*2))},
  ops:o.ops.map(op=>({...op,context:[30,34].includes(op.kind)?['scalar','void','inherited','list','inherited-list-or-void'][op.flags]:op.flags&32?'inherited':op.flags&64?'list':'scalar'}))};
}
