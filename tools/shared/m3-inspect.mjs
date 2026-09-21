import { inspectResult as inspectM2 } from './m2-inspect.mjs';
const decoder = new TextDecoder();
export function inspectResult(r) {
  const o = inspectM2(r), s = r.symbols, m = r.memory, w = a => m[a] | m[a+1] << 8;
  const sv = (id, a) => ({ id, tag: m[a], bank: m[a+1], address: w(a+2), length: w(a+4),
    integer: (w(a+2) << 16) >> 16, bytes: m[a] === 2 ? [...m.slice(w(a+2), w(a+2)+w(a+4))] : [] });
  const names = Array.from({length: Math.min(w(s.NAME_COUNT), s.NAME_CAPACITY)}, (_,i) => {
    const a=s.NAME_BASE+i*8; return { id:i+1, name:'$'+decoder.decode(m.slice(w(a),w(a)+w(a+2))) }; });
  const pads = Array.from({length: Math.min(w(s.PAD_COUNT),s.PAD_CAPACITY)}, (_,i) => {
    const a=s.PAD_BASE+i*8; return { nameId:w(a), name:names[w(a)-1]?.name, scope:w(a+2),
      visible:!!m[a+6], value:sv(w(a+4),s.VARIABLE_BASE+i*8) }; });
  const globals = Array.from({length: Math.min(w(s.GLOBAL_COUNT),s.GLOBAL_CAPACITY)}, (_,i) => {
    const a=s.GLOBAL_BASE+i*8; return { nameId:w(a), name:names[w(a)-1]?.name,
      materialized:!!m[a+4], value:sv(w(a+2),s.VARIABLE_BASE+(128+i)*8) }; });
  const temporaries=Array.from({length: Math.min(w(s.TEMP_COUNT),s.TEMP_CAPACITY)}, (_,i)=>sv(513+i,s.TEMP_BASE+i*8));
  return {...o, svs:o.svs.map((_,i)=>sv(i+1,s.SV_BASE+i*8)), names,pads,globals,temporaries,
    temporaryHighWater:w(s.TEMP_HIGH_WATER), scopeBytes:r.phases.some(p=>p.phase===1) ? w(s.SCOPE_SP)-s.SCOPE_BASE : null,
    scopeHighWaterBytes:r.phases.some(p=>p.phase===1) ? w(s.SCOPE_HIGH_WATER)-s.SCOPE_BASE : null };
}
