import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {createBankMachine} from '../../tools/bank/run.mjs';
import {observeBank} from '../../tools/shared/bank-observation.mjs';
const image=JSON.parse(fs.readFileSync(process.env.BANK_IMAGE_PATH??'build/bank/runtime/image.json'));
for(const depth of [1,40])test(`display reads parser frames after depth ${depth} without selecting banks`,()=>{
 const machine=createBankMachine(image,'print '+'('.repeat(depth)+'1'+')'.repeat(depth)+';',{name:'case.pl',traceLimit:0});
 machine.advance(machine.options.maxTstates,m=>m.phase===2&&!m.cpu.getState().queueDepth);
 assert.equal(machine.done,false);const mapping=[...machine.memory.mapping],time=machine.cpu.getState().tstates;
 const r=observeBank(machine,image);assert.ok(r.compiler.parser.length>0);assert.equal(r.compiler.parser.rows.length,r.compiler.parser.length);
 assert.equal(r.compiler.parser.storage,depth===1?'compiler-page':undefined);
 assert.deepEqual(machine.memory.mapping,mapping);assert.equal(machine.cpu.getState().tstates,time);
 machine.run();assert.equal(machine.exitCode,0);assert.equal(Buffer.from(machine.stdout).toString(),'1');
});
