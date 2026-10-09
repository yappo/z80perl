import test from 'node:test';
import assert from 'node:assert/strict';
import {fixture,run} from './fixture.mjs';
import {load,save} from '../bank-runtime/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';

for(const [entry,source] of [['RUN32_BLESS','my $o=[];bless $o,123;'],['RUN32_METHOD','package A;sub f{1}package main;A->f();'],['RUN32_CALLER','sub f{my @c=caller;}f();']])
 for(const exhausted of ['V32_NAMESPACE','VC_NAMESPACE','BF_NAMESPACE'])test('M25 partial allocation cleanup at '+entry+' with exhausted '+exhausted,()=>{
 const f=fixture(source,`CALL exec32_init\nCALL compiler32_parse\nJP C,failed\n${load('CC32_UNIT_ID')}\nCALL exec32_new\nJP C,failed\n${save('0xE808')}\nCALL exec32_run\nLD (0xE821),A\nlive:\nNOP\n${load('0xE808')}\nCALL exec32_delete\nJP C,failed`);
 f.machine.advance(f.machine.options.maxTstates,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols[entry]&&f.memory.mapping[2]===f.image.kernel.symbolPages[entry]);
 assert.equal(f.machine.done,false,'target handler reached');
 for(let i=0;i<4;i++)f.memory.write(f.symbols[exhausted]+4+i,0);
 f.machine.advance(f.machine.options.maxTstates,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);
 assert.equal(f.machine.done,false);const status=f.memory.read(0xE821);assert.equal(status,7); // First bless may create the package registry vector.
 assert.deepEqual(checkBankOwnership(f.memory,f.symbols).problems,[]);run(f);
});

for(const exhausted of ['V32_NAMESPACE','VC_NAMESPACE','BF_NAMESPACE'])test('M25 partial package registration releases temporary owners: '+exhausted,()=>{
 const f=fixture('package A::B;print 1;',`CALL exec32_init\nCALL compiler32_parse\nLD (0xE821),A\nlive:\nNOP`);
 let visits=0;
 f.machine.advance(f.machine.options.maxTstates,m=>{
  if(m.cpu.getState().queueDepth||m.cpu.getState().registers.pc!==f.symbols.STASH32_COMPONENT||f.memory.mapping[2]!==f.image.kernel.symbolPages.STASH32_COMPONENT)return false;
  return ++visits===8;
 });
 assert.equal(f.machine.done,false,'registration reached after several package entries');
 for(let i=0;i<4;i++)f.memory.write(f.symbols[exhausted]+4+i,0);
 f.machine.advance(f.machine.options.maxTstates,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);
 assert.equal(f.machine.done,false);assert.equal(f.memory.read(0xE821),exhausted==='VC_NAMESPACE'?0:7); // The existing registry vector can grow without a new vector descriptor.
 assert.deepEqual(checkBankOwnership(f.memory,f.symbols).problems,[]);run(f);
});
