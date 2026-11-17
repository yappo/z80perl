import test from 'node:test';
import assert from 'node:assert/strict';
import {record,buffer,u32,storedId} from '../bank-b4/inspect.mjs';
import {program,run,constant,output,perl,load,save,set} from './fixture.mjs';
const b=(kind,flags=0)=>({kind,binding:0,flags});
const declaration=[b(55,4),{kind:29}],print=[{kind:2,operand:1},{kind:29}],end={kind:24};
const bindingRows=[{name:'@a',flags:2}];
const store=(index,value)=>[constant(value),constant(index),b(51,1),{kind:57},{kind:29}];
const stdout=f=>Buffer.from(f.machine.stdout).toString();
const live=f=>{f.machine.advance(100_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);assert.equal(f.machine.done,false,f.machine.fault);};
const globals=f=>{const ctx=record(f,'X32_NAMESPACE',storedId(f,0xE804)),hv=record(f,'V32_NAMESPACE',u32(ctx,16));return record(f,'VC_NAMESPACE',u32(hv,8));};

for(const kind of [50,51,52])test(`reading an absent global array with OP ${kind} leaves the global table empty`,()=>{
  const f=program([0],[(kind===51?constant(0):null),b(kind),...output].filter(Boolean),{bindingRows:[{name:'@a',flags:3}]});live(f);assert.equal(u32(globals(f)),0);run(f);
  assert.equal(stdout(f),perl(kind===50?'print scalar @a;':kind===51?'print $a[0];':'print $#a;'));
});

test('AVREF declares a fresh lexical array and element stores produce mutable elements',()=>{
  const f=program([0,1,7,9],[...declaration,...store(0,2),...store(1,3),b(50),...print,b(52),...print,{kind:53},b(50,64),{kind:2,flags:16},{kind:29},end],{bindingRows});
  run(f);assert.equal(stdout(f),perl('my @a;$a[0]=7;$a[1]=9;print scalar @a;print $#a;print @a;'));
});

for(const index of [-1,-2,-3,-32768])test(`array element ${index} is resolved against the current length`,()=>{
  const f=program([0,1,7,9,index],[...declaration,...store(0,2),...store(1,3),constant(4),b(51),...output],{bindingRows});run(f);
  assert.equal(stdout(f),perl(`my @a=(7,9);print $a[${index}];`));
});

test('writing a negative array index updates the existing scalar and preserves other elements',()=>{
  const f=program([0,1,7,9,-1,10],[...declaration,...store(0,2),...store(1,3),...store(4,5),{kind:53},b(50,64),{kind:2,flags:16},{kind:29},end],{bindingRows});run(f);
  assert.equal(stdout(f),perl('my @a=(7,9);$a[-1]=10;print @a;'));
});

test('writing before the beginning of an array reports range failure without growing it',()=>{
  const f=program([-1,7],[...declaration,...store(0,1)],{bindingRows});run(f,3);assert.equal(stdout(f),'');
});

test('a missing array element passed as a delayed lvalue is created only when STORE writes it',()=>{
  const f=program([2,9],[...declaration,constant(0),b(51,2),constant(1),{kind:57,flags:1},...print,b(50),...print,b(52),...print,end],{bindingRows});run(f);assert.equal(stdout(f),'932');
});

test('reading a delayed element does not grow the array',()=>{
  const f=program([2],[...declaration,constant(0),b(51,2),...print,b(50),...print,end],{bindingRows});run(f);assert.equal(stdout(f),'0');
});

for(const shift of [0,1])test(`${shift?'shift':'pop'} transfers element ownership and leaves the other element`,()=>{
  const f=program([0,1,7,9],[...declaration,...store(0,2),...store(1,3),b(55),{kind:61,flags:shift},...print,{kind:53},b(50,64),{kind:2,flags:16},{kind:29},b(55),{kind:61,flags:shift},...print,b(55),{kind:61,flags:shift},{kind:39},...print,end],{bindingRows});run(f);
  const op=shift?'shift':'pop';assert.equal(stdout(f),perl(`my @a=(7,9);print ${op} @a;print @a;print ${op} @a;print defined(${op} @a);`));
});

test('a mutable global array is created by its first element assignment',()=>{
  const f=program([0,7],[...store(0,1),b(50),...print,constant(0),b(51),...print,end],{bindingRows:[{name:'@a',flags:3}]});run(f);assert.equal(stdout(f),perl('$a[0]=7;print scalar @a;print $a[0];'));
});

test('redeclaration replaces the pad array while an external RV keeps the old array alive',()=>{
  const before=`${load('0xE804')}\nCALL exec32_view\nCALL av32_new\nJP C,failed\n${save('0xE830')}\n${save('C32_VALUE')}\n${load('probe_bindings')}\n${save('C32_BINDING')}
LD HL,(X32_PAD_ID)\nLD DE,(X32_PAD_ID+2)\nCALL pad32_set\nJP C,failed\n${load('0xE830')}\nCALL sv32_make_rv\nJP C,failed\n${save('0xE834')}
${load('0xE830')}\nCALL sv32_release\nJP C,failed\nLD HL,12\nCALL exec32_map`;
  const f=program([],[...declaration,b(50),...output],{bindingRows,before,after:`${load('0xE834')}\nCALL sv32_release\nJP C,failed`});live(f);
  const ctx=record(f,'X32_NAMESPACE',storedId(f,0xE804)),pad=record(f,'V32_NAMESPACE',u32(ctx,12)),v=record(f,'VC_NAMESPACE',u32(pad,8)),now=u32(buffer(f,u32(v,8)),4),old=storedId(f,0xE830);
  assert.notEqual(now,old);assert.equal(u32(record(f,'V32_NAMESPACE',old),4),1);run(f);assert.equal(stdout(f),'0');
});

function populated(last){return `${load('0xE804')}\nCALL exec32_view\nCALL av32_new\nJP C,failed\n${save('0xE830')}\n${save('C32_VALUE')}
${load('probe_bindings')}\n${save('C32_BINDING')}\nLD HL,(X32_PAD_ID)\nLD DE,(X32_PAD_ID+2)\nCALL pad32_set\nJP C,failed
LD BC,7\nCALL sv32_make_iv\nJP C,failed\n${save('0xE834')}\n${save('A32_VALUE')}\n${set('A32_INDEX',last)}\n${load('0xE830')}\nCALL av32_set\nJP C,failed
${load('0xE834')}\nCALL sv32_release\nJP C,failed\n${load('0xE830')}\nCALL sv32_release\nJP C,failed\nLD HL,12\nCALL exec32_map`;}

test('negative indexing uses the full 65537-element length and scalar size returns the full IV',()=>{
  const f=program([-1],[constant(0),b(51),...print,b(50),...print,b(52),...print,end],{bindingRows,before:populated(65536),pages:256});run(f);assert.equal(stdout(f),perl('my @a;$a[65536]=7;print $a[-1],scalar(@a),$#a;'));
});

test('shift moves ID owners across a page boundary and clears the duplicate tail slot',()=>{
  const f=program([-1],[b(55),{kind:61,flags:1},{kind:29},b(50),...print,constant(0),b(51),...print,b(52),...print,end],{bindingRows,before:populated(1024)});run(f);assert.equal(stdout(f),'102471023');
});

test('array enumeration creates deferred aliases for holes only when requested',()=>{
  const f=program([0,9],[{kind:53},b(50,66),{kind:54,flags:64},{kind:29},{kind:29},constant(1),{kind:57,flags:1},...print,b(50),...print,constant(0),b(51),...print,end],{bindingRows,before:populated(2)});run(f);assert.equal(stdout(f),'939');
});

for(const shift of [0,1])test(`${shift?'shift':'pop'} rejects a readonly array without losing element owners`,()=>{
  const before=populated(0)+`\n${load('0xE830')}\nCALL sv32_view\nINC HL\nLD (HL),128`;
  const f=program([],[b(55),{kind:61,flags:shift}],{bindingRows,before});live(f);assert.equal(f.memory.read(0xE820),10);
  const av=record(f,'V32_NAMESPACE',storedId(f,0xE830)),v=record(f,'VC_NAMESPACE',u32(av,8)),id=u32(buffer(f,u32(v,8)));assert.equal(u32(v),1);assert.equal(u32(record(f,'V32_NAMESPACE',id),4),1);run(f,10);
});
