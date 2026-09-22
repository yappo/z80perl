import { m4Options } from './m4-input.mjs';
export function m6Options(bytes,s) {
  const options=m4Options(bytes,s);
  options.writableRanges.push([s.M6_STATE_BASE,s.M6_STATE_END]);
  return options;
}
