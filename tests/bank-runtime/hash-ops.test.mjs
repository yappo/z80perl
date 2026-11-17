import test from 'node:test';
import assert from 'node:assert/strict';
import {record,buffer,u32,storedId} from '../bank-b4/inspect.mjs';
import {program,run,constant,output,perl,load,save,set} from './fixture.mjs';
const b=(kind,flags=0)=>({kind,binding:0,flags});
const mark={kind:53},discard={kind:29},end={kind:24};
const print=[{kind:2,operand:1},discard],printList=[{kind:2,flags:16},discard,end];
const bindingRows=[{name:'%h',flags:4}];
const assign=(ids,{fresh=true,flags=0}={})=>[mark,...ids.map(constant),{kind:59},mark,b(71,fresh?4:0),{kind:58,flags}];
const init=ids=>[...assign(ids),discard];
const stdout=f=>Buffer.from(f.machine.stdout).toString();
const live=f=>{f.machine.advance(100_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);assert.equal(f.machine.done,false,f.machine.fault);};
const contextHash=f=>{const ctx=record(f,'X32_NAMESPACE',storedId(f,0xE804)),pad=record(f,'V32_NAMESPACE',u32(ctx,12)),v=record(f,'VC_NAMESPACE',u32(pad,8)),bytes=buffer(f,u32(v,8));let id;for(let at=0;at<u32(v)*8;at+=8)if(u32(bytes,at)===storedId(f,f.symbols.PROBE_BINDINGS))id=u32(bytes,at+4);assert.notEqual(id,undefined);const hv=record(f,'V32_NAMESPACE',id);assert.equal(hv[0],6);return {id,hv};};

for(const kind of [69,70,72,73,74,75])test(`an absent global hash OP ${kind} does not materialize a global value`,()=>{
  const key=[70,74,75].includes(kind)?[constant(0)]:[];
  const f=program(['x'],[...key,b(kind),...output],{bindingRows:[{name:'%h',flags:5}]});live(f);
  const ctx=record(f,'X32_NAMESPACE',storedId(f,0xE804)),hv=record(f,'V32_NAMESPACE',u32(ctx,16)),v=record(f,'VC_NAMESPACE',u32(hv,8));assert.equal(u32(v),0);run(f);
  assert.equal(stdout(f),[69,72,73].includes(kind)?'0':'');
});

test('hash list assignment consumes pairs and returns RHS count in scalar context',()=>{
  const f=program(['x',7,'y',9],[...assign([0,1,2,3]),...print,b(69),...print,constant(0),b(70),...print,constant(2),b(70),...output],{bindingRows});run(f);assert.equal(stdout(f),perl('my %h;print scalar(%h=(x=>7,y=>9));print scalar %h;print $h{x};print $h{y};'));
});

test('a repeated hash key keeps the last value and releases the superseded value',()=>{
  const f=program(['x',7,9],[...init([0,1,0,2]),b(69),...print,constant(0),b(70),...output],{bindingRows});run(f);assert.equal(stdout(f),perl('my %h=(x=>7,x=>9);print scalar %h;print $h{x};'));
});

test('an odd final key has an undef value, while EXISTS remains true',()=>{
  const f=program(['x'],[...init([0]),constant(0),b(74),...print,constant(0),b(70),{kind:39},...print,b(69),...output],{bindingRows});run(f);assert.equal(stdout(f),perl('my %h=("x");print exists $h{x};print defined $h{x};print scalar %h;'));
});

for(const kind of [69,72,73])test(`hash enumeration ${kind} produces the correct entries without imposing Perl hash order`,()=>{
  const f=program(['x',7,'y',9],[...init([0,1,2,3]),mark,b(kind,64),...printList],{bindingRows});run(f);
  const text=stdout(f),actual=kind===69?[...text.matchAll(/(.)(.)/g)].map(m=>m[1]+m[2]).sort():[...text].sort();
  const expected=perl(`my %h=(x=>7,y=>9);print ${kind===69?'%h':kind===72?'keys %h':'values %h'};`);
  assert.deepEqual(actual,kind===69?[...expected.matchAll(/(.)(.)/g)].map(m=>m[1]+m[2]).sort():[...expected].sort());
});

test('hash assignment in list context returns its final key-value pairs',()=>{
  const f=program(['x',7,'y',9],[mark,...assign([0,1,2,3],{flags:64}),...printList],{bindingRows});run(f);assert.deepEqual([...stdout(f).matchAll(/(.)(.)/g)].map(m=>m[1]+m[2]).sort(),['x7','y9']);
});

test('hash self assignment preserves a frozen RHS across replacement of its storage',()=>{
  const f=program(['x',7],[...init([0,1]),mark,b(69,64),{kind:59},mark,b(71),{kind:58},discard,constant(0),b(70),...output],{bindingRows});run(f);assert.equal(stdout(f),perl('my %h=(x=>7);%h=%h;print $h{x};'));
});

test('EXISTS and DELETE distinguish absence from a stored undef and DELETE returns the removed owner',()=>{
  const f=program(['x',7],[...init([0,1]),constant(0),b(74),...print,constant(0),b(75),...print,constant(0),b(74),...print,b(69),...print,constant(0),b(75),{kind:39},...output],{bindingRows});run(f);
  assert.equal(stdout(f),perl('my %h=(x=>7);print exists $h{x};print delete $h{x};print exists $h{x};print scalar %h;print defined delete $h{x};'));
});

test('HELEM lvalues update the same scalar and are returned as assignable STORE results',()=>{
  const f=program(['x',7,9],[b(71,4),discard,constant(1),constant(0),b(70,1),{kind:57},{kind:62},...print,constant(2),{kind:57,flags:1},...print,constant(0),b(70),...output],{bindingRows});run(f);
  assert.equal(stdout(f),perl('my %h;print($h{x}=7);($h{x}=7)=9;print $h{x};print $h{x};'));
});

test('a deferred hash lvalue is not created by a read and is created by a later STORE',()=>{
  const f=program(['x',7],[b(71,4),discard,constant(0),b(70,2),{kind:62},...print,constant(1),{kind:57,flags:1},...print,b(69),...print,constant(0),b(70),...output],{bindingRows});run(f);assert.equal(stdout(f),'717');
});

for(const key of [12,null])test(`hash keys stringify ${key} without enabling a string-to-number cast`,()=>{
  const f=program([key,7,key===null?'':'12'],[...init([0,1]),constant(2),b(70),...output],{bindingRows});run(f);assert.equal(stdout(f),'7');
});

test('EXISTS returns a readonly boolean with the canonical false string flag',()=>{
  const f=program(['x'],[b(71,4),discard,constant(0),b(74)],{bindingRows});live(f);assert.equal(f.memory.read(0xE820),15);
  const ctx=record(f,'X32_NAMESPACE',storedId(f,0xE804)),av=record(f,'V32_NAMESPACE',u32(ctx,8)),v=record(f,'VC_NAMESPACE',u32(av,8)),id=u32(buffer(f,u32(v,8)));assert.equal(record(f,'V32_NAMESPACE',id)[1],129);run(f,15);
});

test('values of an odd hash pair provide a deferred writable undef when requested',()=>{
  const f=program(['x',7],[...init([0]),mark,b(73,66),{kind:54,flags:64},constant(1),{kind:57,flags:1},discard,constant(0),b(70),...output],{bindingRows});run(f);assert.equal(stdout(f),perl('my %h=("x");for(values %h){$_=7;}print $h{x};'));
});

test('a sliced PV key crossing 64 KiB matches only its selected bytes and leaves the source slice intact',()=>{
  const before=`${load('0xE804')}\nCALL exec32_view\n${set('P32_OFFSET',65535)}\n${set('P32_COUNT',2)}\n${load('probe_literals')}\nCALL pv32_slice\nJP C,failed\n${save('0xE830')}\n${save('C32_VALUE')}
${load('probe_bindings+4')}\n${save('C32_BINDING')}\nLD HL,(X32_PAD_ID)\nLD DE,(X32_PAD_ID+2)\nCALL pad32_set\nJP C,failed\n${load('0xE830')}\nCALL sv32_release\nJP C,failed\nLD HL,12\nCALL exec32_map`;
  const f=program([{length:65537,byte:65},7,'AA'],[mark,{kind:3,binding:1},constant(1),{kind:59},mark,b(71,4),{kind:58},discard,constant(2),b(70),...output],{bindingRows:[...bindingRows,{name:'$key'}],before});live(f);
  const {hv}=contextHash(f),v=record(f,'VC_NAMESPACE',u32(hv,8)),key=u32(buffer(f,u32(v,8))),slice=record(f,'V32_NAMESPACE',storedId(f,0xE830));assert.equal(Buffer.from(buffer(f,key)).toString(),'AA');assert.equal(u32(slice,12),65535);assert.equal(u32(slice,16),2);run(f);assert.equal(stdout(f),'7');
});
