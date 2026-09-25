import fs from 'node:fs';
import assert from 'node:assert/strict';
import {execute} from './observe.mjs';
const examples=[['core','examples/m7/core.pl',0],['finale','examples/m6/finale.pl',35]];
const results=[];
for(const [id,file,exitCode] of examples){
 const {entry}=execute(id,fs.readFileSync(file),{full:true});
 assert.equal(entry.exitCode,exitCode);
 console.log(`\n${file}`);process.stdout.write(entry.stdout);process.stderr.write(entry.stderr);
 console.log(`${entry.termination}; exit ${entry.exitCode}; ${entry.tstates} T-states`);
 results.push({file,...entry});
}
fs.mkdirSync('build/m7',{recursive:true});
fs.writeFileSync('build/m7/demo-result.json',JSON.stringify(results,null,2)+'\n');
