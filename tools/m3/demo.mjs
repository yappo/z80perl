import fs from 'node:fs';
import {runSource,inspectResult} from '../../build/m3/tools.mjs';
const source=fs.readFileSync('examples/m3/variables.pl');
const r=runSource(source), result={source:source.toString(),...inspectResult(r)};
fs.writeFileSync('build/m3/demo-result.json',JSON.stringify(result,null,2)+'\n');
process.stdout.write(r.stdout);process.stderr.write(r.stderr);
console.log(`\n${r.termination}; ${r.state.tstates} T-states`);
if(r.termination!=='normal')process.exitCode=1;
