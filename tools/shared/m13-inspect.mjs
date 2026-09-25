import {inspectResult as inspectM12} from './m12-inspect.mjs';
export function inspectResult(r){const o=inspectM12(r),s=r.symbols;return {...o,ops:o.ops.map(op=>({...op,...([s.OP_AND,s.OP_OR,s.OP_DOR,s.OP_SELECT].includes(op.kind)?{evaluateNext:op.next,alternateNext:op.operand}:{})}))};}
