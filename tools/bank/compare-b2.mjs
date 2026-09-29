import fs from 'node:fs';
import { runSource } from '../../build/m20/tools.mjs';
import { createBankMachine } from './run.mjs';
const image=JSON.parse(fs.readFileSync('build/bank/runtime/image.json'));
const cached=process.argv.includes('--bank-only')?new Map(JSON.parse(fs.readFileSync('build/bank/b2-comparison.json')).results.map(r=>[r.source,r])):null;
const cases=new Map();
for(const file of fs.readdirSync('tests/m20').filter(f=>f.endsWith('.json'))) {
  for(const c of JSON.parse(fs.readFileSync('tests/m20/'+file))) {
    const source=Array.isArray(c)?c[1]:c.source,name=Array.isArray(c)?c[0]:c.name;
    cases.set(source,{name,source,file});
  }
}
const results=[],failures=[];
fs.writeFileSync('build/bank/b2-comparison-progress.jsonl','');
for(const c of cases.values()) {
  const old=cached?.get(c.source);
  const baseline=old?{stdout:old.expected.stdout,stderr:old.expected.stderr,exitCode:old.expected.exitCode,termination:old.expected.termination,fault:old.expected.fault,state:{tstates:old.flatTstates}}:runSource(c.source,{maxTstates:300_000_000});
  // This bound detects broken control flow; actual costs are recorded below.
  const budget=baseline.state.tstates*8+1_000_000;
  const m=createBankMachine(image,c.source,{maxTstates:budget,traceLimit:0}).run();
  const actual={stdout:Buffer.from(m.stdout).toString(),stderr:Buffer.from(m.stderr).toString(),exitCode:m.exitCode,termination:m.termination,fault:m.fault};
  const expected={stdout:baseline.stdout.toString(),stderr:baseline.stderr.toString(),exitCode:baseline.exitCode,termination:baseline.termination,fault:baseline.fault};
  const passed=JSON.stringify(actual)===JSON.stringify(expected);
  const row={...c,passed,actual,expected,flatTstates:baseline.state.tstates,bankTstates:m.cpu.getState().tstates,bankWrites:m.bankWrites,cpuStack:65534-m.minSp};
  results.push(row);if(!passed){failures.push(row);console.log(JSON.stringify(row));}
  fs.appendFileSync('build/bank/b2-comparison-progress.jsonl',JSON.stringify(row)+'\n');
  if(results.length%50===0) console.log(`${results.length}/${cases.size}, failures ${failures.length}`);
}
fs.writeFileSync('build/bank/b2-comparison.json',JSON.stringify({cases:results.length,failures:failures.length,results},null,2)+'\n');
console.log(`${results.length} comparisons, ${failures.length} failures`);
if(failures.length)process.exitCode=1;
