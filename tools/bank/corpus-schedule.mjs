// Scheduling changes only execution order. Each input still boots its own Z80.
export function scheduleCorpus(cases, shards, {mode='round-robin', excluded=new Set(), measuredCosts=new Map()}={}) {
 if(!Number.isInteger(shards)||shards<1)throw Error('Invalid shard count');
 if(!['round-robin','balanced'].includes(mode))throw Error('Unknown corpus schedule');
 const groups=Array.from({length:shards},()=>[]),costs=Array(shards).fill(0);
 const pending=cases.map((value,index)=>({value,index,cost:measuredCosts.get(value.source)??(Number.isSafeInteger(value.tstates)&&value.tstates>0?value.tstates:1)}))
  .filter(({value})=>!excluded.has(value.source));
 if(pending.some(({cost})=>!Number.isSafeInteger(cost)||cost<1))throw Error('Invalid measured cost');
 if(mode==='balanced')pending.sort((a,b)=>b.cost-a.cost||a.index-b.index);
 for(const item of pending){
  let target=item.index%shards;
  if(mode==='balanced'){
   target=0;
   for(let i=1;i<shards;i++)if(costs[i]<costs[target])target=i;
  }
  groups[target].push(item.value);costs[target]+=item.cost;
 }
 return {groups,costs};
}
