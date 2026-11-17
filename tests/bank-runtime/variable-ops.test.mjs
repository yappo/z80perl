import test from 'node:test';
import assert from 'node:assert/strict';
import {record,buffer,u32,storedId} from '../bank-b4/inspect.mjs';
import {program,run,constant,output,perl,load,save,set} from './fixture.mjs';

const binding=(kind,n=0,flags=0)=>({kind,binding:n,flags});
const print=[{kind:2,operand:1},{kind:29}];
const finish={kind:24};
const live=f=>{f.machine.advance(100_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);assert.equal(f.machine.done,false,f.machine.fault);};
const stdout=f=>Buffer.from(f.machine.stdout).toString();
const bindingRows=[{name:'$x',scope:0}];
const padEntry=f=>{const ctx=record(f,'X32_NAMESPACE',storedId(f,0xE804)),pad=record(f,'V32_NAMESPACE',u32(ctx,12)),v=record(f,'VC_NAMESPACE',u32(pad,8));return {v,entries:buffer(f,u32(v,8))};};
const traceBoundary=(f,count)=>{f.machine.advance(100_000_000,m=>m.traceCount===count&&!m.cpu.getState().queueDepth);assert.equal(f.machine.done,false,f.machine.fault);assert.equal(f.machine.traceCount,count);};

test('a declaration builds a mutable lexical SV at execution and scalar assignment preserves its identity',()=>{
  const f=program([12,34],[constant(0),binding(5,0,1),binding(3),...print,constant(1),binding(6,0,4),...print,binding(3),...print,finish],{bindingRows,bindingStart:65536});
  traceBoundary(f,3);const originalId=u32(padEntry(f).entries,4);
  live(f);assert.equal(f.memory.read(0xE820),0);
  const ctx=record(f,'X32_NAMESPACE',storedId(f,0xE804)),pad=record(f,'V32_NAMESPACE',u32(ctx,12)),v=record(f,'VC_NAMESPACE',u32(pad,8)),entries=buffer(f,u32(v,8));
  assert.equal(u32(v,0),1);assert.equal(u32(entries),65536);assert.equal(u32(entries,4),originalId);const scalar=record(f,'V32_NAMESPACE',u32(entries,4));assert.equal(scalar[0],1);assert.equal(scalar[1],0);assert.equal(u32(scalar,8),34);assert.equal(u32(scalar,4),1);
  run(f);assert.equal(stdout(f),perl('my $x=12;print $x;print($x=34);print $x;'));
});

test('an uninitialized declaration is undef and becomes an IV only when incremented',()=>{
  const f=program([],[binding(5),binding(3),{kind:39},...print,binding(13,0,4),...print,binding(3),...print,finish],{bindingRows});
  run(f);assert.equal(stdout(f),perl('my $x;print defined $x;print ++$x;print $x;'));
});

test('reading an undeclared global does not add an entry to the shared globals table',()=>{
  const f=program([],[binding(4),{kind:39},...output],{bindingRows:[{name:'$x',flags:1}]});
  live(f);const ctx=record(f,'X32_NAMESPACE',storedId(f,0xE804)),global=record(f,'V32_NAMESPACE',u32(ctx,16)),v=record(f,'VC_NAMESPACE',u32(global,8));assert.equal(u32(v,0),0);
  run(f);assert.equal(stdout(f),perl('print defined $x;'));
});

test('the first global assignment creates the scalar, and later reads and updates use that scalar',()=>{
  const f=program([7],[constant(0),binding(6),binding(4),...print,binding(13,0,4),...print,binding(4),...print,finish],{bindingRows:[{name:'$x',flags:1}]});
  run(f);assert.equal(stdout(f),perl('$x=7;print $x;print ++$x;print $x;'));
});

for(const [kind,initial,expected] of [[13,null,'01'],[14,null,'-1'],[13,32767,'3276732768'],[14,-32768,'-32768-32769']])test(`postfix ${kind===13?'increment':'decrement'} preserves the old ${initial} value`,()=>{
  const f=program([initial],[constant(0),binding(5,0,1),binding(kind,0,6),...print,binding(3),...print,finish],{bindingRows});
  run(f);assert.equal(stdout(f),expected);
  if(initial===null)assert.equal(stdout(f),perl(`my $x;print $x${kind===13?'++':'--'};print $x;`));
});

test('copying a readonly comparison result into a lexical makes it mutable while preserving false stringification',()=>{
  const f=program([1,2],[constant(0),constant(1),{kind:17},binding(5,0,1),binding(3),...print,binding(13,0,4),...print,finish],{bindingRows});
  run(f);assert.equal(stdout(f),perl('my $x=(1==2);print $x;print ++$x;'));
});

test('nested scope IDs, lexical bindings and globals remain separate',()=>{
  const f=program([7,10,20],[constant(0),binding(6,0),{kind:15,operand:65536},constant(1),binding(5,1,1),binding(3,1),...print,{kind:15,operand:65537},constant(2),binding(5,2,1),binding(3,2),...print,{kind:16},binding(3,1),...print,{kind:16},binding(4,0),...print,finish],{bindingRows:[{name:'$x',flags:1},{name:'$x',scope:65536},{name:'$x',scope:65537}],bindingStart:0x80000000});
  run(f);assert.equal(stdout(f),perl('$x=7;{my $x=10;print $x;{my $x=20;print $x;}print $x;}print $x;'));
});

test('leaving scope releases the pad owner but an escaping reference retains its scalar',()=>{
  // This driver preloads a pad scalar and an external RV using Z80 helpers.
  // The real LEAVE OP then removes the pad owner while the RV remains alive.
  const before=`${load('0xE804')}\nCALL exec32_view\nLD BC,42\nCALL sv32_make_iv\nJP C,failed\n${save('0xE830')}\n${save('C32_VALUE')}
${load('probe_bindings')}\n${save('C32_BINDING')}\nLD HL,(X32_PAD_ID)\nLD DE,(X32_PAD_ID+2)\nCALL pad32_set\nJP C,failed
${load('0xE830')}\nCALL sv32_make_rv\nJP C,failed\n${save('0xE834')}\n${load('0xE830')}\nCALL sv32_release\nJP C,failed\nLD HL,12\nCALL exec32_map`;
  const f=program([],[{kind:15,operand:1},binding(3),...print,{kind:16},finish],{bindingRows:[{name:'$x',scope:1}],before,after:`${load('0xE834')}\nCALL sv32_release\nJP C,failed`});
  live(f);assert.equal(f.memory.read(0xE820),0);
  const ctx=record(f,'X32_NAMESPACE',storedId(f,0xE804)),pad=record(f,'V32_NAMESPACE',u32(ctx,12)),v=record(f,'VC_NAMESPACE',u32(pad,8));assert.equal(u32(buffer(f,u32(v,8)),4),0);
  const scalar=record(f,'V32_NAMESPACE',storedId(f,0xE830));assert.equal(u32(scalar,4),1);assert.equal(u32(scalar,8),42);
  run(f);assert.equal(stdout(f),'42');
});

test('repeated entry reuses the binding slot and each declaration creates a fresh scalar',()=>{
  const f=program([1,2],[{kind:15,operand:1},constant(0),binding(5,0,1),binding(3),...print,{kind:16},{kind:15,operand:1},constant(1),binding(5,0,1),binding(3),...print,{kind:16},finish],{bindingRows:[{name:'$x',scope:1}]});
  traceBoundary(f,4);const first=u32(padEntry(f).entries,4);traceBoundary(f,11);const second=u32(padEntry(f).entries,4);assert.notEqual(second,first);assert.throws(()=>record(f,'V32_NAMESPACE',first),/Missing/);
  live(f);const ctx=record(f,'X32_NAMESPACE',storedId(f,0xE804)),pad=record(f,'V32_NAMESPACE',u32(ctx,12)),v=record(f,'VC_NAMESPACE',u32(pad,8));assert.equal(u32(v,0),1);assert.equal(u32(buffer(f,u32(v,8)),4),0);
  run(f);assert.equal(stdout(f),'12');
});

test('two contexts can share globals while their lexical pads remain independent',()=>{
  const before=`${load('0xE804')}\nCALL exec32_view\nLD HL,(X32_GLOBAL_ID)\nLD DE,(X32_GLOBAL_ID+2)\n${save('X32_GLOBAL_INPUT')}\nLD HL,12\nCALL exec32_map
${load('0xE800')}\nCALL exec32_new\nJP C,failed\n${save('0xE808')}\nCALL exec32_run\nJP C,failed`;
  const f=program([],[binding(13,0,4),...print,binding(5,1),binding(13,1,4),...print,finish],{bindingRows:[{name:'$g',flags:1},{name:'$x'}],before,after:`${load('0xE808')}\nCALL exec32_delete\nJP C,failed`});
  run(f);assert.equal(stdout(f),'1121');
});

for(const rows of [[{kind:16}],[{kind:15,operand:1}], [{kind:15,operand:0}]])test(`unbalanced scope operations report an error and context destruction releases owners (${JSON.stringify(rows)})`,()=>{
  const f=program([],rows);run(f,17);
});

test('many nested lexical scopes use a growing vector, not the former fixed scope stack',()=>{
  const f=program([],[...Array.from({length:70},(_,i)=>({kind:15,operand:65536+i})),...Array.from({length:70},()=>({kind:16})),finish]);
  run(f);assert.equal(f.machine.traceCount,141);
});
