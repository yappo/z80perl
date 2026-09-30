import {allocatorFixture as standalone,word} from '../bank-b3/helpers.mjs';
import {kernelFixture} from './kernel-fixture.mjs';
export {word};
export function allocatorFixture(body,options={}) {
  if(process.env.BANK_B4_LINKED==='1')return kernelFixture(body,options);
  // Every SV can own or assign a substring lvalue. Include its real scalar,
  // PV and range dependencies even in a narrow standalone value probe.
  const extraIncludes=[...(options.extraIncludes??[])];
  if(extraIncludes.includes('value.inc'))for(const file of ['string.inc','scalar-access.inc','substr-range.inc','substr-alias.inc','function.inc'])if(!extraIncludes.includes(file))extraIncludes.push(file);
  return standalone(body,{...options,extraIncludes});
}
