export function opTreeRows(ops, rootId) {
  const byId=new Map(ops.map(o=>[o.id,o])),seen=new Set(),rows=[];
  // A bounded view can contain several subtrees whose parents are outside it.
  const linked=new Set(ops.flatMap(o=>[o.child,o.sibling]));
  const roots=[rootId,...ops.filter(o=>!linked.has(o.id)).map(o=>o.id)];
  const pending=roots.reverse().map(id=>({id,depth:0}));
  while(pending.length){
    const {id,depth}=pending.pop(),o=byId.get(id);
    if(!o||seen.has(id))continue;
    seen.add(id);rows.push({o,depth});
    if(o.sibling)pending.push({id:o.sibling,depth});
    if(o.child)pending.push({id:o.child,depth:depth+1});
  }
  for(const o of ops)if(!seen.has(o.id))rows.push({o,depth:0});
  return rows;
}
