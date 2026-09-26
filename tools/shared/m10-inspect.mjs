import {inspectResult as inspectM9} from './m9-inspect.mjs';
export function inspectResult(r){
 const o=inspectM9(r),s=r.symbols,m=r.memory,w=a=>m[a]|m[a+1]<<8,blocks=[];
 for(let a=s.HEAP_BASE;(s.ABI_VERSION<18 || r.phases.some(p=>p.phase===2)) && a<s.HEAP_END;){
  const size=w(a);if(size<4||a+size>s.HEAP_END)break;
  blocks.push({address:a,payload:a+4,size,refcount:w(a+2)});a+=size;
 }
 return {...o,heap:{capacity:s.HEAP_CAPACITY,used:w(s.HEAP_USED),highWater:w(s.HEAP_HIGH_WATER),live:w(s.HEAP_LIVE),blocks}};
}
