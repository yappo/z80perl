import test from 'node:test';
import assert from 'node:assert/strict';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
import {record,u32,storedId} from '../bank-b4/inspect.mjs';
import {load,save,set,finish} from '../bank-runtime/fixture.mjs';
import {word} from '../bank-b4/fixture.mjs';
const initialize=`LD HL,128\nCALL mm_init\nCALL mm_small_init\nCALL buf_init\nCALL vec_init\nCALL sv32_init\nCALL unit32_init\nCALL exec32_init`;
const setup=`${initialize}\nCALL unit32_new\nJP C,failed\n${save('0xE800')}\nCALL exec32_new\nJP C,failed\n${save('0xE804')}\nCALL exec32_view\nJP C,failed\nCALL stack32_enter\n${set('ST32_FLOOR',0)}`;
const stack=`LD HL,(X32_VALUES)\nLD DE,(X32_VALUES+2)`;
const cleanup=`XOR A\nLD (ST32_ACTIVE),A\nLD HL,12\nCALL exec32_map\n${load('0xE804')}\nCALL exec32_delete\nJP C,failed\n${load('0xE800')}\nCALL unit32_release\nJP C,failed`;
const free=f=>{f.machine.run();assert.equal(f.machine.exitCode,0,JSON.stringify({fault:f.machine.fault,exit:f.machine.exitCode,stdout:f.machine.stdout}));assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);};
const pause=f=>{f.machine.advance(f.machine.options.maxTstates,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);assert(!f.machine.done);};

test('record namespaces in switched pages resolve their current root even at identical CPU addresses',()=>{
 const select=p=>`LD A,${p}\nOUT (0x98),A\nXOR A\nOUT (0x99),A`;
 const view=at=>`${load(at)}\nLD A,6\nCALL record_view\nJP C,failed`;
 const f=kernelFixture(`${initialize}\nLD IX,0xC800
${select(12)}\nLD HL,32\nCALL record_init\nCALL record_new\nJP C,failed\n${save('0xE900')}\n${view('0xE900')}\nLD (HL),65\nLD A,(HL)\nOUT (0xF0),A
${select(13)}\nLD HL,32\nCALL record_init\nCALL record_new\nJP C,failed\n${save('0xE904')}\n${view('0xE904')}\nLD (HL),66\nLD A,(HL)\nOUT (0xF0),A
${select(12)}\n${view('0xE900')}\nLD A,(HL)\nOUT (0xF0),A\n${load('0xE900')}\nCALL record_delete\nJP C,failed
${select(13)}\n${view('0xE904')}\nLD A,(HL)\nOUT (0xF0),A\n${load('0xE904')}\nCALL record_delete\nJP C,failed\n${select(12)}\n${finish}`,{pages:128});
 free(f);assert.deepEqual(f.machine.stdout,[65,66,65,66]);assert.equal(f.memory.mapping[12],12);
});

test('cached identity lookup performs no data-window selection and invalidates raw directory removal',()=>{
 const f=kernelFixture(`${initialize}\nLD IX,0xE800\nLD HL,32\nCALL record_init\nCALL record_new\nJP C,failed\n${save('0xE820')}\nCALL id_get\nJP C,failed\n${save('0xE82C')}\nLD A,1\nOUT (0xF5),A\n${load('0xE820')}\nCALL id_get\nJP C,failed\nLD A,2\nOUT (0xF5),A\n${load('0xE820')}\nCALL id_dir_delete\nJP C,failed\n${load('0xE820')}\nCALL id_get\nOUT (0xF0),A\n${load('0xE82C')}\nCALL mm_small_free\nJP C,failed\n${finish}`,{pages:128});
 const writes=[];f.machine.options.observeBus=e=>{if(e.kind==='io-write'&&f.machine.phase===1&&e.port>=0x8a&&e.port<=0x9b)writes.push(e);};
 free(f);assert.deepEqual(f.machine.stdout,[5]);assert.equal(writes.length,0);assert.equal(f.memory.mapping[5],5);
});

test('cached identities distinguish table collisions and survive record address reuse',()=>{
 const f=kernelFixture(`${initialize}\nLD IX,0xE800\nLD HL,32\nCALL record_init
CALL record_new\nJP C,failed\n${save('0xE820')}\nCALL id_get\nJP C,failed
${set('0xE804',65)}\nCALL record_new\nJP C,failed\n${save('0xE824')}\nCALL id_get\nJP C,failed
${load('0xE820')}\nCALL id_get\nJP C,failed\n${load('0xE824')}\nCALL record_delete\nJP C,failed
${load('0xE820')}\nCALL record_delete\nJP C,failed
${load('0xE820')}\nCALL id_get\nOUT (0xF0),A
CALL id_namespace_init\nLD HL,32\nLD (IX+12),L\nLD (IX+13),H
CALL record_new\nJP C,failed\n${save('0xE828')}\nCALL id_get\nJP C,failed
LD A,10\n${load('0xE828')}\nCALL record_view\nJP C,failed\nLD (HL),77
${load('0xE828')}\nCALL record_delete\nJP C,failed\n${finish}`,{pages:128});
 free(f);assert.deepEqual(f.machine.stdout,[5]);assert.equal(storedId(f,0xE828),1);
});

test('initializing another directory preserves cached live identities in permanent namespaces',()=>{
 const f=kernelFixture(`${initialize}\nLD IX,0xE800\nLD HL,32\nCALL record_init\nCALL record_new\nJP C,failed\n${save('0xE900')}\nCALL id_get\nJP C,failed
LD IX,0xE810\nCALL id_dir_init\nLD IX,0xC800\nCALL id_dir_init
LD A,1\nOUT (0xF5),A\nLD IX,0xE800\n${load('0xE900')}\nCALL id_get\nJP C,failed
LD A,2\nOUT (0xF5),A\n${load('0xE900')}\nCALL record_delete\nJP C,failed\n${finish}`,{pages:128});
 const writes=[];f.machine.options.observeBus=e=>{if(e.kind==='io-write'&&f.machine.phase===1&&e.port>=0x8a&&e.port<=0x9b)writes.push(e);};
 free(f);assert.equal(writes.length,0);
});

test('owned stack operations reuse the selected page and preserve one owner across repeated transfers',()=>{
 const f=kernelFixture(`${setup}\nLD BC,123\nCALL sv32_make_iv\nJP C,failed\n${save('ST32_VALUE')}\n${save('0xE808')}
${stack}\nCALL stack32_push_owned\nJP C,failed\n${stack}\nCALL stack32_pop\nJP C,failed\n${save('ST32_VALUE')}
LD A,1\nOUT (0xF5),A\nLD BC,100
repeat_transfer:\nPUSH BC\n${stack}\nCALL stack32_push_owned\nJP C,failed\n${stack}\nCALL stack32_pop\nJP C,failed\n${save('ST32_VALUE')}\nPOP BC\nDEC BC\nLD A,B\nOR C\nJR NZ,repeat_transfer
LD A,2\nOUT (0xF5),A\nlive:\nNOP\n${load('ST32_VALUE')}\nCALL sv32_release\nJP C,failed\n${cleanup}\n${finish}`,{pages:128,maxTstates:100_000_000});
 const writes=[];f.machine.options.observeBus=e=>{if(e.kind==='io-write'&&f.machine.phase===1&&[0x90,0x91].includes(e.port))writes.push(e);};
 pause(f);assert.equal(writes.length,0);assert.equal(storedId(f,f.symbols.ST32_VALUE),storedId(f,0xE808));assert.equal(u32(record(f,'V32_NAMESPACE',storedId(f,0xE808)),4),1);free(f);
});

test('dedicated stack pages grow across 1024 elements and borrowed values return to the caller on truncation',()=>{
 const f=kernelFixture(`${setup}\nLD BC,321\nCALL sv32_make_iv\nJP C,failed\n${save('ST32_VALUE')}\n${save('0xE808')}
LD BC,1025
push_many:\nPUSH BC\n${stack}\nCALL stack32_push\nJP C,failed\nPOP BC\nDEC BC\nLD A,B\nOR C\nJR NZ,push_many
${set('ST32_DISTANCE',1024)}\n${stack}\nCALL stack32_peek\nJP C,failed\n${save('0xE80C')}
${set('ST32_COUNT',0)}\n${stack}\nCALL stack32_truncate\nJP C,failed\nlive:\nNOP
${load('0xE808')}\nCALL sv32_release\nJP C,failed\n${cleanup}\n${finish}`,{pages:128,maxTstates:100_000_000});
 pause(f);assert.equal(storedId(f,0xE80C),storedId(f,0xE808));assert.equal(u32(record(f,'V32_NAMESPACE',storedId(f,0xE808)),4),1);free(f);
});

test('failed owned push at a page-growth boundary preserves count, existing elements and the caller owner',()=>{
 const f=kernelFixture(`${setup}\nLD BC,19\nCALL sv32_make_iv\nJP C,failed\n${save('ST32_VALUE')}\n${save('0xE808')}
LD BC,1024
push_full:\nPUSH BC\n${stack}\nCALL stack32_push\nJP C,failed\nPOP BC\nDEC BC\nLD A,B\nOR C\nJR NZ,push_full
${set('BF_NAMESPACE+4',0)}\n${stack}\nCALL stack32_push_owned\nOUT (0xF0),A
${stack}\nCALL av32_length\nJP C,failed\n${save('0xE810')}\nlive:\nNOP
${set('ST32_COUNT',0)}\n${stack}\nCALL stack32_truncate\nJP C,failed
${load('0xE808')}\nCALL sv32_release\nJP C,failed\n${cleanup}\n${finish}`,{pages:128,maxTstates:100_000_000});
 pause(f);assert.deepEqual(f.machine.stdout,[7]);assert.equal(storedId(f,0xE810),1024);assert.equal(u32(record(f,'V32_NAMESPACE',storedId(f,0xE808)),4),1025);free(f);
});

test('cached identities retain high-word bits and separate namespaces with the same ID',()=>{
 const f=kernelFixture(`${initialize}\nLD IX,0xE800\nLD HL,32\nCALL record_init\n${set('0xE804',65537)}\nCALL record_new\nJP C,failed\n${save('0xE820')}\nCALL id_get\nJP C,failed\n${save('0xE830')}
LD IX,0xE840\nLD HL,32\nCALL record_init\n${set('0xE844',65537)}\nCALL record_new\nJP C,failed\n${save('0xE824')}\nCALL id_get\nJP C,failed\n${save('0xE834')}
LD IX,0xE800\n${load('0xE820')}\nCALL id_get\nJP C,failed\n${save('0xE838')}
LD HL,1\nLD DE,0\nCALL id_get\nOUT (0xF0),A
${load('0xE820')}\nCALL record_delete\nJP C,failed
LD IX,0xE840\n${load('0xE824')}\nCALL record_delete\nJP C,failed\n${finish}`,{pages:128});
 free(f);assert.deepEqual(f.machine.stdout,[5]);assert.equal(storedId(f,0xE838),storedId(f,0xE830));assert.notEqual(storedId(f,0xE830),storedId(f,0xE834));
});

for(const nextId of [2,65500])test(`temporary SV records reuse the current leaf, cross u32 ID ranges and reclaim it with the last owner (${nextId})`,()=>{
 const f=kernelFixture(`${initialize}\nLD BC,7\nCALL sv32_make_iv\nJP C,failed\n${save('0xE808')}
${set('V32_NAMESPACE+4',nextId)}\nLD BC,520
new_temporary:\nPUSH BC\nLD BC,9\nCALL sv32_make_iv\nJP C,failed\n${save('0xE80C')}\nCALL sv32_release\nJP C,failed
${load('0xE80C')}\nCALL sv32_view\nCP 5\nJP NZ,failed
POP BC\nDEC BC\nLD A,B\nOR C\nJR NZ,new_temporary
live:\nNOP\n${load('0xE808')}\nCALL sv32_release\nJP C,failed\n${finish}`,{pages:128,maxTstates:100_000_000});
 pause(f);assert.equal(storedId(f,0xE80C),nextId+519);assert.equal(word(f.memory,f.symbols.V32_NAMESPACE+8),1);assert.equal(u32(record(f,'V32_NAMESPACE',storedId(f,0xE808)),4),1);
 const used=111-word(f.memory,f.symbols.MM_FREE_COUNT);assert.ok(used<=4,`retained pages grow without bound: ${used}`);free(f);assert.equal(word(f.memory,f.symbols.V32_NAMESPACE),65535);assert.equal(f.memory.read(f.symbols.ID_TEMP_VALID),0);
});

test('failure publishing a new SV leaf preserves the old value and returns all unpublished allocation',()=>{
 const f=kernelFixture(`${initialize}\nLD BC,31\nCALL sv32_make_iv\nJP C,failed\n${save('0xE808')}
LD HL,(MM_FREE_COUNT)\nLD (0xE818),HL\nLD HL,1024\nCALL mm_small_alloc\nJP C,failed\n${save('0xE820')}\nLD HL,1024\nCALL mm_small_alloc\nJP C,failed\n${save('0xE824')}\nLD HL,(MM_FREE_COUNT)\nLD (0xE814),HL\nLD B,L
exhaust_pages:\nPUSH BC\nCALL mm_page_alloc\nJP C,failed\nPOP BC\nPUSH HL\nDJNZ exhaust_pages
${set('V32_NAMESPACE+4',256)}\nLD BC,32\nCALL sv32_make_iv\nOUT (0xF0),A
LD HL,(0xE814)\nLD B,L
return_pages:\nPOP HL\nPUSH BC\nCALL mm_page_free\nJP C,failed\nPOP BC\nDJNZ return_pages
${load('0xE820')}\nCALL mm_small_free\nJP C,failed\n${load('0xE824')}\nCALL mm_small_free\nJP C,failed\nlive:\nNOP\n${load('0xE808')}\nCALL sv32_release\nJP C,failed\n${finish}`,{pages:128,maxTstates:100_000_000});
 pause(f);assert.deepEqual(f.machine.stdout,[1]);assert.equal(word(f.memory,f.symbols.V32_NAMESPACE+8),1);assert.equal(word(f.memory,f.symbols.V32_NAMESPACE+4),256);assert.equal(u32(record(f,'V32_NAMESPACE',storedId(f,0xE808)),4),1);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),word(f.memory,0xE818));free(f);
});


test('resident caches and substr work areas do not overlap the CPU stack or each other',()=>{
 const f=kernelFixture(finish),s=f.symbols;
 const ranges=[
  ['ID lookup cache',0xF100,0xF500],
  ['directory scratch',s.ID_TEMP_PAGE,s.ID_GROWN+16],
  ['substr read path',s.AR32_WORK,s.AR32_WORK+80],
  ['substr write path',s.AW32_WORK,s.AW32_WORK+80],
  ['record allocation cache',s.ID_ALLOC_CACHE,s.ID_ALLOC_CACHE+512],
  ['CPU stack',f.image.symbols.CPU_STACK_MIN,f.image.symbols.CPU_STACK_TOP+2],
 ].sort((a,b)=>a[1]-b[1]);
 for(const [name,start,end] of ranges){assert(Number.isInteger(start)&&Number.isInteger(end),name);assert(start>=0xF000&&end<=0x10000&&start<end,name);}
 for(let i=1;i<ranges.length;i++)assert(ranges[i-1][2]<=ranges[i][1],`${ranges[i-1][0]} overlaps ${ranges[i][0]}`);
});
