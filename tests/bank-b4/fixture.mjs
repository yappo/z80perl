import {allocatorFixture as standalone,word} from '../bank-b3/helpers.mjs';
import {kernelFixture} from './kernel-fixture.mjs';
export {word};
export function allocatorFixture(body,options={}) {
  if(process.env.BANK_B4_LINKED==='1')return kernelFixture(body,options);
  // The full SV/AV implementation now includes private paged-stack access.
  // That dependency graph exceeds a contiguous 16 KiB test ROM. Execute it
  // through the real permanently mapped helpers and banked production code.
  // Narrow page/directory/vector/range probes retain standalone coverage.
  if(options.extraIncludes?.includes('value.inc'))return kernelFixture(body,options);
  return standalone(body,options);
}
