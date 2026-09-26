import { m13Options } from './m13-input.mjs';
export function m14Options(bytes,s){ const o=m13Options(bytes,s); o.writableRanges.push([s.M14_STATE_BASE,s.M14_STATE_END]); return o; }
