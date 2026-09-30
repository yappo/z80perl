import test from 'node:test';
import assert from 'node:assert/strict';
import {scheduleCorpus} from '../../tools/bank/corpus-schedule.mjs';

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
