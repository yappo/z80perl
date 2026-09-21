import { m3Options } from './m3-input.mjs';
export function m4Options(bytes,s) {
  const options=m3Options(bytes,s);
  options.writableRanges.push([s.M4_STATE_BASE,s.M4_STATE_END]);
  return options;
}
