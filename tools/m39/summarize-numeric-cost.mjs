import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
const dir='build/m39/numeric-cost';
const rows=fs.readdirSync(dir).filter(f=>/-\d+-m3[89]\.json$/.test(f)).map(f=>JSON.parse(fs.readFileSync(path.join(dir,f))));
for(const r of rows){assert.equal(r.termination,'normal');assert.equal(r.stdout,r.reference.stdout);assert.equal(r.stderr,r.reference.stderr);
  assert.equal(Object.values(r.phaseTstates).reduce((a,b)=>a+b,0),r.tstates);}
const paired=[];
for(const b of rows.filter(x=>x.image==='m39')){
  const a=rows.find(x=>x.image==='m38'&&x.case.id===b.case.id&&x.case.code===b.case.code);
  if(a)paired.push({id:b.case.id,n:b.case.n,a,b,ratio:{total:b.tstates/a.tstates,
    parse:b.phaseTstates.parse/a.phaseTstates.parse,run:b.phaseTstates.run/a.phaseTstates.run,
    iteration:b.iteration?.mean/a.iteration?.mean,
    memoryWrites:b.runCounts.memoryWrites/a.runCounts.memoryWrites,
    bankWrites:b.runCounts.bankWrites/a.runCounts.bankWrites}});
}
const ops=fs.readdirSync(dir).filter(f=>f.endsWith('.ops.json')).map(f=>{
  const o=JSON.parse(fs.readFileSync(path.join(dir,f))),r=JSON.parse(fs.readFileSync(path.join(dir,o.source)));
  assert.equal(o.hash,r.hash);return {...o,case:r.case.id,image:r.image};
});
const summary={runs:rows.length,inputs:new Set(rows.map(r=>r.case.code)).size,paired,ops};
fs.writeFileSync(path.join(dir,'summary.json'),JSON.stringify(summary,null,2)+'\n');
const f=x=>Number.isFinite(x)?x.toFixed(3):'-', k=x=>f(x/1000),m=x=>f(x/1e6);
const table=(head,items)=>[head,'|'+head.split('|').slice(1,-1).map(()=>'---').join('|')+'|',...items].join('\n');
const parts=[];
parts.push('### Program phases (million T-states)',table('| case | image | startup | input | parse | prepare | run | shutdown | total |',
 rows.filter(r=>r.case.n===undefined).map(r=>`| ${r.case.id} | ${r.image} | ${Object.values(r.phaseTstates).map(m).join(' | ')} | ${m(r.tstates)} |`)));
parts.push('### Paired loops (thousand T-states per cycle)',table('| case | M38 | M39 | cycle ratio | total ratio | run writes ratio | run bank port writes ratio |',
 paired.filter(r=>r.n===16).map(r=>`| ${r.id} | ${k(r.a.iteration.mean)} | ${k(r.b.iteration.mean)} | ${f(r.ratio.iteration)} | ${f(r.ratio.total)} | ${f(r.ratio.memoryWrites)} | ${f(r.ratio.bankWrites)} |`)));
parts.push('### M39-only loops',table('| case | cycle (thousand T) | run (million T) | parse (million T) | shutdown (million T) | total (million T) |',
 rows.filter(r=>r.image==='m39'&&!r.case.paired&&r.case.n===16).map(r=>`| ${r.case.id} | ${k(r.iteration.mean)} | ${m(r.phaseTstates.run)} | ${m(r.phaseTstates.parse)} | ${m(r.phaseTstates.shutdown)} | ${m(r.tstates)} |`)));
parts.push('### OP intervals (thousand T-states)',table('| case | kind | M38 | M39 | ratio |',
 ops.filter(o=>o.image==='m39'&&o.matching.length).map(b=>{const a=ops.find(o=>o.image==='m38'&&o.case===b.case),am=a?.matching[0]?.mean,bm=b.matching[0].mean;
 return `| ${b.case} | ${b.targetKind} | ${k(am)} | ${k(bm)} | ${f(bm/am)} |`;})));
parts.push('### Scaling',table('| case | n | image | cycle (thousand T) | run (million T) | shutdown (million T) | total (million T) |',
 rows.filter(r=>['control','add','wide-add','nv-add'].includes(r.case.id)).map(r=>`| ${r.case.id} | ${r.case.n} | ${r.image} | ${k(r.iteration.mean)} | ${m(r.phaseTstates.run)} | ${m(r.phaseTstates.shutdown)} | ${m(r.tstates)} |`)));
fs.writeFileSync(path.join(dir,'tables.md'),parts.join('\n\n')+'\n');
console.log(JSON.stringify({runs:summary.runs,inputs:summary.inputs,opProfiles:ops.length}));
