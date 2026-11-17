// Current-image test entry points. Builds stay in package scripts so all
// selected files see the same image throughout one run.
import {spawnSync} from 'node:child_process';
const groups={
 smoke:[
  'tests/bank-m54/smoke.test.mjs',
  'tests/bank-m54/scan-bound.test.mjs',
  'tests/bank-m53/record-access.test.mjs',
 ],
 scalar:[
  'tests/bank-b4/scalar-access.test.mjs',
  'tests/bank-b4/substr-alias.test.mjs',
  'tests/bank-b4/short-buffer.test.mjs',
  'tests/bank-runtime/scalar-ops.test.mjs',
  'tests/bank-runtime/substr-alias.test.mjs',
  'tests/bank-m54/scan-bound.test.mjs',
 ],
 shutdown:[
  'tests/bank-m54/shutdown.test.mjs',
  'tests/bank-b5/lifecycle.test.mjs',
  'tests/bank-b5/m35-release.test.mjs',
  'tests/bank-b6/m35-destroy.test.mjs',
  'tests/bank-b6/m35-state.test.mjs',
  'tests/bank-m49/implicit-close.test.mjs',
 ],
};
const group=process.argv[2]??'smoke';
if(!groups[group])throw Error('Choose smoke, scalar or shutdown');
const result=spawnSync(process.execPath,['--test',...groups[group]],{stdio:'inherit',env:{...process.env,BANK_B4_LINKED:'1'}});
if(result.error)throw result.error;
process.exitCode=result.status??1;
