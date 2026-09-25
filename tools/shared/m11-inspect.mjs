// Observe CPU-produced frames, binding saves and function definitions only.
import {inspectResult as inspectM10} from './m10-inspect.mjs';
export function inspectResult(r){
 const o=inspectM10(r),s=r.symbols,m=r.memory,w=a=>m[a]|m[a+1]<<8;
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
