import { m13Options } from './m13-input.mjs';
export function m18Options(bytes,s){ const o=m13Options(bytes,s); o.writableRanges.push([s.M14_STATE_BASE,s.M14_STATE_END]); o.writableRanges.push([s.M16_STATE_BASE,s.LOOP_END]); o.compileReadOnlyRanges=[[s.POOL_BASE,s.M14_TABLE_REGION_END],[s.HEAP_BASE,s.HEAP_END]]; return o; }
