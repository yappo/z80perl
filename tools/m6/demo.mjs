import fs from 'node:fs';
import {runSource,inspectResult} from '../../build/m6/tools.mjs';
const results={};
for(const name of ['diagnostics','finale']){
  const source=fs.readFileSync(`examples/m6/${name}.pl`),r=runSource(source);
  results[name]={source:source.toString(),...inspectResult(r)};
  console.log(`\n${name}:`);process.stdout.write(r.stdout);process.stderr.write(r.stderr);
  console.log(`${r.termination}; exit ${r.exitCode}; ${r.state.tstates} T-states`);
  if(r.fault || r.exitCode!==(name==='finale'?35:0))process.exitCode=1;
}
fs.writeFileSync('build/m6/demo-result.json',JSON.stringify(results,null,2)+'\n');
