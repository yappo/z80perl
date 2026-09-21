import { m2Options } from './m2-input.mjs';
export function m3Options(bytes, s) {
  const options = m2Options(bytes, s);
  options.writableRanges.push([s.NAME_BASE, s.GLOBAL_END], [s.VARIABLE_BASE, s.VARIABLE_END],
    [s.M3_STATE_BASE, s.M3_STATE_END], [s.TEMP_BASE, s.TEMP_END],
    [s.SCOPE_BASE, s.SCOPE_END], [s.COMPILE_SCOPE_BASE, s.COMPILE_SCOPE_END]);
  return options;
}
