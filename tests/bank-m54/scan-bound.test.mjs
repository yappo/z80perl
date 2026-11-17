import test from 'node:test';
import assert from 'node:assert/strict';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
import {load,save,set} from '../bank-runtime/fixture.mjs';
import {u32} from '../bank-b4/inspect.mjs';

for (const [ids,bound] of [[[],1],[[65536],65536],[[65536,65537],65536],[[65536,131072],1],[[0xfffffffe],0xffffff00]]) {
 test('namespace scan lower bound for '+JSON.stringify(ids),()=>{
  const f=kernelFixture(`LD HL,32
CALL mm_init
CALL mm_small_init
CALL buf_init
CALL vec_init
CALL sv32_init
${ids.map((id,i)=>`${set('V32_NAMESPACE+4',id)}\nCALL sv32_new\nJP C,failed\n${save('probe_ids+'+i*4)}`).join('\n')}
LD HL,(MM_FREE_COUNT)
LD (0xE828),HL
LD IX,V32_NAMESPACE
LD IY,0xABCD
CALL id_namespace_scan_begin
JP C,failed
${save('0xE820')}
LD (0xE824),IX
LD (0xE826),IY
LD HL,(MM_FREE_COUNT)
LD (0xE82A),HL
${ids.map((_,i)=>`${load('probe_ids+'+i*4)}\nCALL sv32_release\nJP C,failed`).join('\n')}
LD IX,V32_NAMESPACE
CALL id_namespace_scan_begin
JP C,failed
${save('0xE82C')}
XOR A
OUT (0xF2),A
HALT
failed:
OUT (0xF2),A
HALT
probe_ids: DS ${ids.length*4}`,{pages:32});
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);
  const word=at=>f.memory.read(at)+256*f.memory.read(at+1);
  assert.equal(u32(f.memory.peekCpu(0xE820,4)),bound);
  assert.equal(word(0xE824),f.symbols.V32_NAMESPACE);assert.equal(word(0xE826),0xabcd);
  assert.equal(word(0xE828),word(0xE82A),'scan does not allocate');
  assert.equal(u32(f.memory.peekCpu(0xE82C,4)),ids.length?ids.at(-1)+1:1);
  assert.equal(f.memory.mapping[5],5);assert.equal(word(f.symbols.MM_FREE_COUNT),15);
 });
}

for(const [ids,queries] of [
 [[],[[0,null]]],
 [[65536,65539],[[0,65536],[65536,65536],[65537,65539],[65540,null]]],
 [[1,0x80000000,0xffffffff],[[0,1],[2,0x80000000],[0x80000001,0xffffffff],[0xffffffff,0xffffffff]]],
])test('sparse directory successors for '+JSON.stringify(ids),()=>{
 const f=kernelFixture(`LD HL,32
CALL mm_init
CALL mm_small_init
CALL buf_init
CALL vec_init
CALL sv32_init
${ids.map((id,i)=>`${set('V32_NAMESPACE+4',id)}\nCALL sv32_new\nJP C,failed\n${save('probe_ids+'+i*4)}`).join('\n')}
LD HL,(MM_FREE_COUNT)
LD (0xE828),HL
LD IX,V32_NAMESPACE
LD IY,0xABCD
${queries.map(([key],i)=>`LD HL,${key&65535}\nLD DE,${Math.floor(key/65536)}\nCALL id_directory_next\nLD (probe_errors+${i}),A\n${save('probe_results+'+i*4)}`).join('\n')}
LD (0xE824),IX
LD (0xE826),IY
LD HL,(MM_FREE_COUNT)
LD (0xE82A),HL
${ids.map((_,i)=>`${load('probe_ids+'+i*4)}\nCALL sv32_release\nJP C,failed`).join('\n')}
LD HL,0
LD DE,0
LD IX,V32_NAMESPACE
CALL id_directory_next
LD (0xE82C),A
XOR A
OUT (0xF2),A
HALT
failed:
OUT (0xF2),A
HALT
probe_ids: DS ${ids.length*4}
probe_results: DS ${queries.length*4}
probe_errors: DS ${queries.length}`,{pages:32});
 f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);
 for(const [i,[,expected]] of queries.entries()){
  assert.equal(f.memory.read(f.symbols.PROBE_ERRORS+i),expected===null?5:0);
  if(expected!==null)assert.equal(u32(f.memory.peekCpu(f.symbols.PROBE_RESULTS+i*4,4)),expected);
 }
 const word=at=>f.memory.read(at)+256*f.memory.read(at+1);
 assert.equal(word(0xE824),f.symbols.V32_NAMESPACE);assert.equal(word(0xE826),0xabcd);
 assert.equal(word(0xE828),word(0xE82A));assert.equal(f.memory.read(0xE82C),5);
 assert.equal(word(f.symbols.MM_FREE_COUNT),15);assert.equal(f.memory.mapping[5],5);
});
