import test from 'node:test';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
import {word} from '../bank-b4/fixture.mjs';
import assert from 'node:assert/strict';
import {record,buffer,u32,storedId} from '../bank-b4/inspect.mjs';
import {program,run,constant,output,perl,load,save,set,init,finish,options} from './fixture.mjs';

const mark={kind:53},list=(flags=0)=>({kind:54,flags}),printList=[{kind:2,flags:16},{kind:29},{kind:24}];
const stdout=f=>Buffer.from(f.machine.stdout).toString();
const live=f=>{f.machine.advance(100_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);assert.equal(f.machine.done,false,f.machine.fault);};
const binding=(kind,flags=0)=>({kind,binding:0,flags});
const bindingRows=[{name:'$x'}];

for(const [values,expected] of [[[],''],[[1,2,3],'3'],[[1,null],'']])test(`scalar LIST preserves the last value for ${JSON.stringify(values)}`,()=>{
  const f=program(values,[mark,...values.map((_,i)=>constant(i)),list(),...output]);run(f);assert.equal(stdout(f),expected);
  assert.equal(stdout(f),perl(`print scalar(${values.length?values.map(x=>x===null?'undef':x).join(','):'()'});`));
});

test('list context flattens nested MARK/LIST ranges and marked print preserves order',()=>{
  const f=program([1,2,3,4],[mark,constant(0),mark,constant(1),constant(2),list(64),constant(3),list(64),{kind:2,operand:4},{kind:29},{kind:24}]);run(f);assert.equal(stdout(f),perl('print (1,(2,3),4);'));
});

test('marked print accepts both empty and nonempty evaluated argument lists',()=>{
  const f=program([12,34],[mark,{kind:2,flags:16},{kind:29},mark,constant(0),constant(1),...printList]);run(f);assert.equal(stdout(f),'1234');
});

for(const want of [0,1,2])test(`dynamic LIST uses active context ${want}`,()=>{
  const before=`${load('0xE804')}\nCALL exec32_view\nLD A,${want}\nLD (X32_WANT),A\nLD HL,12\nCALL exec32_map`;
  const f=program([1,2],[mark,mark,constant(0),constant(1),list(32),...printList],{before});run(f);assert.equal(stdout(f),want===2?'12':'2');
});

for(const rows of [[list()],[{kind:59}],[mark],[mark,constant(0),{kind:29},constant(0),{kind:29},list(),{kind:29},list()]])test(`unbalanced list marks fail explicitly and all owners are recovered: ${JSON.stringify(rows)}`,()=>{
  const f=program([1],rows);run(f,18);
});

test('MARK below the current call floor is rejected before changing the mark vector',()=>{
  const before=`${load('0xE804')}\nCALL exec32_view\n${set('X32_FLOOR',1)}\nLD HL,12\nCALL exec32_map`;
  const f=program([],[mark,list()],{before});run(f,18);
});

for(const flags of [0,1])test(`STORE ordering ${flags} mutates the same scalar and returns its value`,()=>{
  const inputs=flags?[binding(56),constant(1)]:[constant(1),binding(56)];
  const f=program([7,9],[constant(0),binding(5,1),...inputs,{kind:57,flags},...output,binding(3),...output],{bindingRows});run(f);assert.equal(stdout(f),perl('my $x=7;print ($x=9);print $x;'));
});

test('LVALUE creates an unset global only on write and STORE returns an assignable target',()=>{
  const f=program([7,9],[constant(0),binding(56),{kind:57},{kind:62},{kind:2,operand:1},{kind:29},constant(1),{kind:57,flags:1},...output,binding(4),...output],{bindingRows:[{name:'$x',flags:1}]});run(f);assert.equal(stdout(f),perl('print ($x=7);($x=7)=9;print $x;print $x;'));
});

test('STORE rejects a readonly target and cleans up both popped argument owners',()=>{
  const f=program([7,9],[constant(0),constant(1),{kind:57}]);run(f,10);assert.equal(stdout(f),'');
});

test('FREEZE copies the marked RHS before later assignments can change its source',()=>{
  const f=program([7,9],[constant(0),binding(5,1),mark,binding(3),{kind:59},constant(1),binding(56),{kind:57},{kind:29},...printList,binding(3),...output],{bindingRows});run(f);assert.equal(stdout(f),'79');
});

test('FREEZE turns readonly literal values into independent mutable scalar snapshots',()=>{
  const f=program([7],[mark,constant(0),{kind:59},list(64)],{});live(f);assert.equal(f.memory.read(0xE820),15);
  const ctx=record(f,'X32_NAMESPACE',storedId(f,0xE804)),av=record(f,'V32_NAMESPACE',u32(ctx,8)),v=record(f,'VC_NAMESPACE',u32(av,8)),id=u32(buffer(f,u32(v,8))),sv=record(f,'V32_NAMESPACE',id);
  assert.notEqual(id,storedId(f,f.symbols.PROBE_LITERALS));assert.equal(sv[1],0);assert.equal(u32(sv,4),1);assert.equal(u32(sv,8),7);run(f,15);
});

test('70 nested marks use managed storage and return to an empty mark stack',()=>{
  const f=program([],[...Array(70).fill(mark),...Array.from({length:70},()=>list(64)),{kind:24}]);run(f);assert.equal(f.machine.traceCount,141);
});

for(const pages of [128,256])test(`MARK above 65535: ${pages} pages ${pages===128?'reports growth OOM without leaks':'preserves the position and floor'}`,()=>{
  const before=`${load('0xE804')}\nCALL exec32_view\n${set('A32_INDEX',65535)}\n${set('A32_VALUE',0)}
LD HL,(X32_VALUES)\nLD DE,(X32_VALUES+2)\nCALL av32_set\nJP C,failed\n${set('X32_FLOOR',65536)}\nLD HL,12\nCALL exec32_map`;
  const f=program([7],[mark,constant(0),list(),...output],{before,pages});run(f,pages===128?1:0);assert.equal(stdout(f),pages===128?'':'7');
});

test('an out-of-range stored mark is rejected without shrinking the mark vector',()=>{
  const before=`${load('0xE804')}\nCALL exec32_view\n${set('VC_COUNT',1)}\nLD HL,(X32_MARKS)\nLD DE,(X32_MARKS+2)\nCALL vec_resize\nJP C,failed
${set('VC_INDEX',0)}\n${set('VC_ITEM',65536)}\nLD HL,(X32_MARKS)\nLD DE,(X32_MARKS+2)\nCALL vec_write\nJP C,failed\nLD HL,12\nCALL exec32_map`;
  const f=program([],[list()],{before});live(f);assert.equal(f.memory.read(0xE820),18);
  const ctx=record(f,'X32_NAMESPACE',storedId(f,0xE804)),marks=record(f,'VC_NAMESPACE',u32(ctx,24));assert.equal(u32(marks),1);run(f,18);
});


test('failure to allocate the new mark vector releases earlier context roots',()=>{
  const f=kernelFixture(`${init}\nCALL unit32_new\nJP C,failed\n${save('0xE800')}
LD HL,(MM_FREE_COUNT)\nLD (0xE820),HL\n${set('VC_NAMESPACE+4',0xFFFFFFFC)}
${load('0xE800')}\nCALL exec32_new\nLD (0xE824),A\nLD HL,(MM_FREE_COUNT)\nLD (0xE822),HL
live:\nNOP\n${load('0xE800')}\nCALL unit32_release\nJP C,failed\n${finish}`,options);
  live(f);assert.equal(f.memory.read(0xE824),7);assert.equal(word(f.memory,0xE820),word(f.memory,0xE822));assert.equal(u32(record(f,'U32_NAMESPACE',storedId(f,0xE800)),0),1);assert.equal(f.memory.mapping[12],12);
  f.machine.run();assert.equal(f.machine.exitCode,0);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);
});
