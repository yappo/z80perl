import test from 'node:test';
import assert from 'node:assert/strict';
import {scheduleCorpus} from '../../tools/bank/corpus-schedule.mjs';
import {corpusCosts} from '../../tools/bank/corpus-costs.mjs';
import {createHash} from 'node:crypto';

const cases=[10,90,20,80,30,70,40,60,50].map((tstates,i)=>({source:'input'+i,tstates}));
test('balanced schedule preserves every pending original exactly once',()=>{
 const excluded=new Set(['input2','input6']);
 const result=scheduleCorpus(cases,3,{mode:'balanced',excluded});
 assert.deepEqual(result.groups.map(g=>g.map(c=>c.source)),[['input1','input4','input0'],['input3','input8'],['input5','input7']]);
 assert.deepEqual(result.costs,[130,130,130]);
 const all=result.groups.flat();
 assert.equal(new Set(all.map(c=>c.source)).size,7);
 assert.deepEqual(all.map(c=>c.source).sort(),cases.filter(c=>!excluded.has(c.source)).map(c=>c.source).sort());
 for(const c of all)assert.ok(cases.includes(c));
 assert.deepEqual(scheduleCorpus(cases,3,{mode:'balanced',excluded}),result);
});
test('round-robin keeps historical shard membership after exclusion',()=>{
 assert.deepEqual(scheduleCorpus(cases,3,{excluded:new Set(['input0'])}).groups.map(g=>g.map(c=>c.source)),
  [['input3','input6'],['input1','input4','input7'],['input2','input5','input8']]);
});
test('equal costs use original order and missing costs receive finite work',()=>{
 const inputs=Array.from({length:5},(_,i)=>({source:String(i)}));
 assert.deepEqual(scheduleCorpus(inputs,2,{mode:'balanced'}).groups.map(g=>g.map(c=>c.source)),[['0','2','4'],['1','3']]);
 assert.deepEqual(scheduleCorpus(inputs,8,{mode:'balanced',excluded:new Set(inputs.map(c=>c.source))}).costs,Array(8).fill(0));
 assert.throws(()=>scheduleCorpus(inputs,0));assert.throws(()=>scheduleCorpus(inputs,2,{mode:'other'}));
});
test('measured costs change scheduling without changing inputs or old expectations',()=>{
 const inputs=[{source:'a',tstates:1,code:0},{source:'b',tstates:1,code:5},{source:'c',tstates:1,code:0}];
 const before=structuredClone(inputs), costs=new Map([['a',2],['b',9],['c',3]]);
 const result=scheduleCorpus(inputs,2,{mode:'balanced',measuredCosts:costs});
 assert.deepEqual(result.costs,[9,5]);assert.equal(result.groups[0][0],inputs[1]);
 assert.deepEqual(inputs,before);assert.equal(result.groups.flat().length,3);
 assert.throws(()=>scheduleCorpus(inputs,2,{measuredCosts:new Map([['a',0]])}));
});
test('historical report must cover exact source hashes once with complete costs',()=>{
 const hash=s=>createHash('sha256').update(s).digest('hex');
 const inputs=[{source:'a'},{source:'b'}];
 const summary={count:2,rows:inputs.map((c,i)=>({sourceSha256:hash(c.source),tstates:i+1}))};
 assert.deepEqual([...corpusCosts(inputs,summary)],[['a',1],['b',2]]);
 for(const modify of [s=>s.rows.pop(),s=>s.rows[1]=s.rows[0],s=>s.rows[1].sourceSha256=hash('c'),s=>s.rows[0].tstates=NaN]){
  const s=structuredClone(summary);modify(s);assert.throws(()=>corpusCosts(inputs,s));
 }
});
