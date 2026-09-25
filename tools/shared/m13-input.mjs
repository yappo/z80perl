import { m12Options } from './m12-input.mjs';
export function m13Options(bytes,s){ const o=m12Options(bytes,s); o.writableRanges.push([s.M13_STATE_BASE,s.M13_STATE_END]); return o; }
