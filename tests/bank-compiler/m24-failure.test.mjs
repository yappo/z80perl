import test from 'node:test';
import assert from 'node:assert/strict';
import {fixture,run} from './fixture.mjs';
import {load,save,set} from '../bank-runtime/fixture.mjs';
import {checkBankOwnership,readU32} from '../../tools/shared/bank-inspect.mjs';

for(const exhausted of ['V32_NAMESPACE','VC_NAMESPACE','BF_NAMESPACE'])test('M24 releases partial local and glob state after runtime '+exhausted+' exhaustion',()=>{
 for(const source of ['local $x=2;print $x;','*{"f"}=sub{1};']){
  const f=fixture(source,`CALL exec32_init\nCALL compiler32_parse\nJP C,failed\n${load('CC32_UNIT_ID')}\nCALL exec32_new\nJP C,failed\n${save('0xE808')}\n${set(exhausted+'+4',0)}\n${load('0xE808')}\nCALL exec32_run\nLD (0xE821),A\nlive:\nNOP\n${load('0xE808')}\nCALL exec32_delete\nJP C,failed`);
  f.machine.advance(f.machine.options.maxTstates,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);
  assert.equal(f.machine.done,false);assert.equal(f.memory.read(0xE821),7);
  assert.deepEqual(checkBankOwnership(f.memory,f.symbols).problems,[]);run(f);
 }
});

test('M24 terminal die keeps a valid save stack until execution context cleanup restores it',()=>{
 const f=fixture('$x=1;sub f{for $x(2){local $x=3;die "stop\\n"}}f();',`CALL exec32_init\nCALL compiler32_parse\nJP C,failed\n${load('CC32_UNIT_ID')}\nCALL exec32_new\nJP C,failed\n${save('0xE808')}\nCALL exec32_run\nLD (0xE821),A\nlive:\nNOP\n${load('0xE808')}\nCALL exec32_delete\nJP C,failed`);
 f.machine.advance(f.machine.options.maxTstates,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);
 assert.equal(f.machine.done,false);assert.notEqual(f.memory.read(0xE821),0);assert.equal(Buffer.from(f.machine.stderr).toString(),'stop\n');
 const v=checkBankOwnership(f.memory,f.symbols);assert.deepEqual(v.problems,[]);
 assert(v.vector(readU32(v.contexts[0].state,f.symbols.X32_LOCALS-0xc000)).length>0);run(f);
});
