import {inspectResult as inspectM11} from './m11-inspect.mjs';
export function inspectResult(r){
 const o=inspectM11(r),s=r.symbols,m=r.memory,w=a=>m[a]|m[a+1]<<8;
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
