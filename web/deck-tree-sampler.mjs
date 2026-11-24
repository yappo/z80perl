import {createDisplayReader, observeBank} from '../tools/shared/bank-observation.mjs';
import {staticOperand} from './op-inspection.mjs';

// OPs can still be added or folded during parsing. A finished unit can be
// sent once and then followed with just the active OP id on each CPU sample.
export function treeSampler(session, include = () => true) {
  const published = new Set();
  return unitId => {
    const {machine,image} = session;
    if (!unitId || published.has(unitId)) return null;
    const limits = {maxRows:1024, maxBytes:4*1024*1024};
    const selection = machine.phase === 1 ? {followOp:true} : {unitId};
    const {ops,selectedUnit,latestCompiledOp} = observeBank(machine,image,{...selection,treeOnly:true,...limits});
    if (!ops.length) return null;
    const complete = machine.phase >= 2 && !!selectedUnit.root;
    if (complete) published.add(unitId);
    const view = createDisplayReader(machine.memory,image.kernel.symbols,limits);
    const latest = latestCompiledOp && include(latestCompiledOp) ? latestCompiledOp.id : null;
    return {...selectedUnit,complete,latest,ops:ops.filter(op => op.kind && include(op)).map(op => ({
      ...op, preview:complete ? staticOperand(view,op,unitId) : null
    }))};
  };
}
