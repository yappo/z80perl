import {inspectResult as inspectM16} from './m16-inspect.mjs';
export function inspectResult(r){
 const o=inspectM16(r),s=r.symbols,m=r.memory,w=a=>m[a]|m[a+1]<<8;
 const names=o.names.map((n,i)=>({...n,sigil:['$','@','%'][m[s.NAME_BASE+i*8+7]],name:['$','@','%'][m[s.NAME_BASE+i*8+7]]+n.name.slice(1)}));
 const hashes=o.dynamicSVs.filter(v=>v.tag===6).map(v=>({...v,count:v.length/2,entries:Array.from({length:Math.min(v.length/2,1023)},(_,i)=>({keyId:w(v.address+i*4),valueId:w(v.address+i*4+2)}))}));
 const hashAliases=o.dynamicSVs.filter(v=>v.tag===7).map(v=>({...v,hashId:v.address,keyId:v.length}));
 const loops={...o.loops,frames:o.loops.frames.map(f=>({...f,exit:(f.flags&8)?w(s.OP_BASE+(f.next-1)*s.OP_SIZE+4):f.exit,listOperator:!!(f.flags&8),operator:(f.flags&8)?["map","grep","sort"][f.flags&3]:null,extraOwner:(f.flags&8)?w(f.address+24):0,blockResult:(f.flags&8)?w(f.address+28):0,savedFloor:(f.flags&8)?w(f.address+26):null,sortCursor:(f.flags&8)?w(f.address+30):null}))};
 return {...o,loops,names,hashes,hashAliases,references:o.dynamicSVs.filter(v=>v.tag===8).map(v=>({...v,referentId:v.address})),pads:o.pads.map(p=>({...p,name:names[p.nameId-1]?.name})),globals:o.globals.map(p=>({...p,name:names[p.nameId-1]?.name}))};
}
