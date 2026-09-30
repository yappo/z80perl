import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {createBankMachine} from '../../tools/bank/run.mjs';
import {checkBankOwnership,readU32} from '../../tools/shared/bank-inspect.mjs';
const image=JSON.parse(fs.readFileSync(process.env.BANK_IMAGE_PATH??'build/bank/runtime/image.json')),symbols=image.kernel.symbols;
for(const source of ['print 2+3*4;','sub K(){2+3}print K();','print join("-",1,2),length("abc");'])test('constant evaluation OP boundaries preserve owners: '+source,()=>{
 const m=createBankMachine(image,source,{name:'case.pl',traceLimit:0});let parsing=0,running=0,last=-1;
 const boundary=m=>{const s=m.cpu.getState();return !s.queueDepth&&s.registers.pc===symbols.RUN32_NEXT&&m.memory.mapping[2]===image.kernel.symbolPages.RUN32_NEXT&&s.tstates!==last;};
 while(!m.done){m.advance(m.options.maxTstates,boundary);if(m.done)break;last=m.cpu.getState().tstates;
  const result=checkBankOwnership(m.memory,symbols,{unitRoots:[readU32(m.memory.peekCpu(symbols.M32_UNIT,4))]});
  assert.deepEqual(result.problems,[],`phase ${m.phase}, t=${last}`);
  if(m.phase===1)parsing++;else if(m.phase===3)running++;else assert.fail('unexpected phase '+m.phase);
 }
 assert.equal(m.exitCode,0,m.fault);assert.ok(parsing>0);assert.ok(running>0);
});
