import {allocatorFixture as standalone,word} from '../bank-b3/helpers.mjs';
import {kernelFixture} from './kernel-fixture.mjs';
export {word};
export function allocatorFixture(body,options={}) {
  if(process.env.BANK_B4_LINKED==='1')return kernelFixture(body,options);
  // The full SV/AV implementation now includes private paged-stack access.
  // That dependency graph exceeds a contiguous 16 KiB test ROM. Execute it
  // through the real permanently mapped helpers and banked production code.
  // Vector deletion now also releases its optional hash index. Check that
  // production ownership path instead of omitting it in a standalone probe.
  // Narrow page/directory/range probes retain standalone coverage.
  if(options.extraIncludes?.some(n=>n==='value.inc'||n==='vector.inc'))return kernelFixture(body,options);
  return standalone(body,options);
}
