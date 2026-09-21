import fs from 'node:fs';
import {runSource,inspectResult} from '../../build/m4/tools.mjs';
const source=fs.readFileSync('examples/m4/branches.pl');
const r=runSource(source), result={source:source.toString(),...inspectResult(r)};
fs.writeFileSync('build/m4/demo-result.json',JSON.stringify(result,null,2)+'\n');
process.stdout.write(r.stdout);process.stderr.write(r.stderr);
console.log(`\n${r.termination}; ${r.state.tstates} T-states`);
if(r.termination!=='normal')process.exitCode=1;
