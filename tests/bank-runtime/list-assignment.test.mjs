import test from 'node:test';
import assert from 'node:assert/strict';
import {record,buffer,u32,storedId} from '../bank-b4/inspect.mjs';
import {program,run,constant,output,perl,load,save,set} from './fixture.mjs';
const mark={kind:53},freeze={kind:59},discard={kind:29};
const b=(kind,binding=0,flags=0)=>({kind,binding,flags});
const print=[{kind:2,operand:1},discard],printList=[{kind:2,flags:16},discard,{kind:24}];
const globals=[{name:'$x',flags:1},{name:'$y',flags:1}];
const arrays=[{name:'@a',flags:2},{name:'@b',flags:2}];
const assign=(rhs,lhs,flags=0)=>[mark,...rhs,freeze,mark,...lhs,{kind:58,flags}];
const initArray=(ids,binding=0)=>[...assign(ids.map(constant),[b(55,binding,4)]),discard];
const showArray=(binding=0)=>[mark,b(50,binding,64),...printList];
const stdout=f=>Buffer.from(f.machine.stdout).toString();
const live=f=>{f.machine.advance(100_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);assert.equal(f.machine.done,false,f.machine.fault);};

for(const values of [[],[7],[7,9],[7,9,11]])test(`scalar list assignment counts the ${values.length} RHS values and fills missing values with undef`,()=>{
  const f=program(values,[...assign(values.map((_,i)=>constant(i)),[b(56),b(56,1)]),...print,b(4),...print,b(4,1),...output],{bindingRows:globals});run(f);
  assert.equal(stdout(f),perl(`print scalar(($x,$y)=(${values.join(',')}));print $x;print $y;`));
});

test('FREEZE preserves scalar swap values before the LHS is changed',()=>{
  const f=program([1,2],[constant(0),b(6),constant(1),b(6,1),...assign([b(4,1),b(4)],[b(56),b(56,1)]),...print,b(4),...print,b(4,1),...output],{bindingRows:globals});run(f);assert.equal(stdout(f),perl('$x=1;$y=2;print scalar(($x,$y)=($y,$x));print $x;print $y;'));
});

for(const flags of [0,64])test(`duplicate scalar LHS targets are returned after every write (flags ${flags})`,()=>{
  const f=program([1,2],[mark,...assign([constant(0),constant(1)],[b(56),b(56)],flags),...printList],{bindingRows:globals});run(f);
  assert.equal(stdout(f),perl(flags?'print (($x,$x)=(1,2));':'print scalar(($x,$x)=(1,2));'));
});

for(const flags of [0,64])test(`empty LHS preserves assignment context ${flags}`,()=>{
  const f=program([1,2],[mark,...assign([constant(0),constant(1)],[],flags),...printList]);run(f);assert.equal(stdout(f),perl(flags?'print (()=(1,2));':'print scalar(()=(1,2));'));
});

test('a readonly scalar target is rejected and pending RHS and LHS owners are released',()=>{
  const f=program([7,null],assign([constant(0)],[constant(1)]));run(f,10);
});

test('an array target consumes the remaining RHS, and a later scalar receives undef',()=>{
  const bindingRows=[...arrays,{name:'$x',flags:1},{name:'$y',flags:1}];
  const f=program([1,2,3],[...assign([constant(0),constant(1),constant(2)],[b(56,2),b(55,0,4),b(56,3)]),...print,b(4,2),...print,b(4,3),{kind:39},...print,...showArray()],{bindingRows});run(f);
  assert.equal(stdout(f),perl('my @a;print scalar(($x,@a,$y)=(1,2,3));print $x;print defined $y;print @a;'));
});

test('array self assignment keeps a frozen RHS and creates independent mutable elements',()=>{
  const f=program([7,9],[...initArray([0,1]),...assign([b(50,0,64)],[b(55)]),discard,...showArray()],{bindingRows:arrays});run(f);assert.equal(stdout(f),perl('my @a=(7,9);@a=@a;print @a;'));
});

test('list assignment returns scalar and expanded array targets in their final order',()=>{
  const f=program([1,2,3],[mark,...assign([constant(0),constant(1),constant(2)],[b(56,1),b(55,0,4)],64),...printList],{bindingRows:[arrays[0],globals[0]]});run(f);
  assert.equal(stdout(f),perl('my @a;print (($x,@a)=(1,2,3));'));
});

test('later array targets receive an empty list and repeated array targets use their final contents',()=>{
  const f=program([7,9],[...initArray([0]),mark,...assign([constant(1)],[b(55),b(55)],64),...printList,b(50),...output],{bindingRows:arrays});run(f);
  assert.equal(stdout(f),perl('my @a=(7);print ((@a,@a)=(9));print scalar @a;'));
});

for(const front of [0,1])for(const args of [[],[2],[2,3]])test(`${front?'unshift':'push'} snapshots ${args.length} values and returns the new array size`,()=>{
  const f=program([7,9,1,2],[...initArray([0,1]),mark,...args.map(constant),b(55),{kind:60,flags:front},...print,...showArray()],{bindingRows:arrays});run(f);
  const rhs=args.map(i=>[7,9,1,2][i]);assert.equal(stdout(f),perl(`my @a=(7,9);print ${front?'unshift':'push'}(@a${rhs.length?','+rhs.join(','):''});print @a;`));
});

for(const front of [0,1])test(`${front?'unshift':'push'} @a,@a copies values without aliasing existing elements`,()=>{
  const f=program([7,9,0,100],[...initArray([0,1]),mark,b(50,0,64),b(55),{kind:60,flags:front},discard,constant(3),constant(2),b(51,0,1),{kind:57},discard,...showArray()],{bindingRows:arrays});run(f);
  assert.equal(stdout(f),perl(`my @a=(7,9);${front?'unshift':'push'} @a,@a;$a[0]=100;print @a;`));
});

test('unshift resolves a delayed missing argument before shifting the original elements',()=>{
  const f=program([7,9,3],[...initArray([0,1]),mark,constant(2),b(51,0,2),b(55),{kind:60,flags:1},...print,...showArray()],{bindingRows:arrays});run(f);assert.equal(stdout(f),perl('my @a=(7,9);print unshift(@a,$a[3]);print @a;'));
});

test('list-assigned array elements remain mutable and can be updated through a STORE result',()=>{
  const f=program([7,9,0,11],[...initArray([0,1]),constant(3),constant(2),b(51,0,1),{kind:57},...print,...showArray()],{bindingRows:arrays});run(f);assert.equal(stdout(f),perl('my @a=(7,9);print ($a[0]=11);print @a;'));
});

function seedArray(last,{reference=false}={}){return `${load('0xE804')}\nCALL exec32_view\nCALL av32_new\nJP C,failed\n${save('0xE830')}\n${save('C32_VALUE')}
${load('probe_bindings')}\n${save('C32_BINDING')}\nLD HL,(X32_PAD_ID)\nLD DE,(X32_PAD_ID+2)\nCALL pad32_set\nJP C,failed
LD BC,7\nCALL sv32_make_iv\nJP C,failed\n${save('0xE834')}\n${save('A32_VALUE')}\n${set('A32_INDEX',last)}\n${load('0xE830')}\nCALL av32_set\nJP C,failed
${reference?`${load('0xE834')}\nCALL sv32_make_rv\nJP C,failed\n${save('0xE838')}`:''}
${load('0xE834')}\nCALL sv32_release\nJP C,failed\n${load('0xE830')}\nCALL sv32_release\nJP C,failed\nLD HL,12\nCALL exec32_map`;}

for(const pages of [128,256])test(`push from 65536 to 65537 entries ${pages===128?'preserves the old array on OOM':'returns the full IV array length'}`,()=>{
  const f=program([9,-1],[mark,constant(0),b(55),{kind:60},...print,constant(1),b(51),...print,b(50),...output],{bindingRows:arrays,before:seedArray(65535),pages});live(f);
  const av=record(f,'V32_NAMESPACE',storedId(f,0xE830)),v=record(f,'VC_NAMESPACE',u32(av,8));assert.equal(u32(v),pages===128?65536:65537);assert.equal(u32(record(f,'V32_NAMESPACE',storedId(f,0xE834)),4),1);run(f,pages===128?1:0);assert.equal(stdout(f),pages===128?'':perl('my @a;$a[65535]=7;print push(@a,9);print $a[-1],scalar(@a);'));
});

test('unshift keeps references to existing scalars while moving their slots',()=>{
  const f=program([9],[mark,constant(0),b(55),{kind:60,flags:1},discard,...showArray()],{bindingRows:arrays,before:seedArray(0,{reference:true}),after:`${load('0xE838')}\nCALL sv32_release\nJP C,failed`});live(f);
  const av=record(f,'V32_NAMESPACE',storedId(f,0xE830)),v=record(f,'VC_NAMESPACE',u32(av,8)),old=storedId(f,0xE834);assert.equal(u32(buffer(f,u32(v,8)),4),old);assert.equal(u32(record(f,'V32_NAMESPACE',old),4),2);assert.equal(u32(record(f,'V32_NAMESPACE',old),8),7);run(f);assert.equal(stdout(f),'97');
});

test('replacing an array releases its old slot owner but an external reference keeps that old scalar',()=>{
  const f=program([9],[...assign([constant(0)],[b(55)]),discard,...showArray()],{bindingRows:arrays,before:seedArray(0,{reference:true}),after:`${load('0xE838')}\nCALL sv32_release\nJP C,failed`});live(f);
  const old=storedId(f,0xE834);assert.equal(u32(record(f,'V32_NAMESPACE',old),4),1);assert.equal(u32(record(f,'V32_NAMESPACE',old),8),7);run(f);assert.equal(stdout(f),'9');
});

for(const front of [0,1])for(const add of [false,true])test(`${front?'unshift':'push'} on readonly AV with ${add?1:0} new items follows fixed Perl`,()=>{
  const before=seedArray(0)+`\n${load('0xE830')}\nCALL sv32_view\nINC HL\nLD (HL),128`;
  const f=program([9],[mark,...(add?[constant(0)]:[]),b(55),{kind:60,flags:front},...output],{bindingRows:arrays,before});live(f);
  const error=front||add?10:0,av=record(f,'V32_NAMESPACE',storedId(f,0xE830)),v=record(f,'VC_NAMESPACE',u32(av,8));assert.equal(u32(v),1);run(f,error);assert.equal(stdout(f),error?'':'1');
  assert.equal(perl(`my @a=(7);Internals::SvREADONLY(@a,1);my $r=eval{${front?'unshift':'push'}(@a${add?',9':''})};print($@?'E':$r);print ':',scalar @a;`),error?'E:1':'1:1');
});
