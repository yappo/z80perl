import { inspectResult as inspectM3 } from './m3-inspect.mjs';
export function inspectResult(r) {
  const o=inspectM3(r);
  return {...o, ops:o.ops.map(op=>({...op,...(op.kind===r.symbols.OP_COND_EXPR?{trueNext:op.next,falseNext:op.operand}:{})}))};
}
