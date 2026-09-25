import { m2Options } from './m2-input.mjs';
export function m11Options(bytes,s) {
  const options=m2Options(bytes,s);
  options.writableRanges.push([s.HEAP_BASE,s.HEAP_END], [s.M10_STATE_BASE,s.M10_STATE_END],[s.M11_STATE_BASE,s.M11_STATE_END],[s.CALL_BASE,s.FUNC_END],[s.PAD_SAVE_BASE,s.PAD_SAVE_END],[s.NAME_BASE,s.GLOBAL_END], [s.M3_STATE_BASE,s.M3_STATE_END],
    [s.M4_STATE_BASE,s.M4_STATE_END], [s.M6_STATE_BASE,s.M6_STATE_END],
    [s.M9_STATE_BASE,s.M9_STATE_END], [s.POOL_BASE,s.POOL_END],
    [s.SCOPE_BASE,s.SCOPE_END], [s.COMPILE_SCOPE_BASE,s.COMPILE_SCOPE_END]);
  return options;
}
