import test from 'node:test';
import assert from 'node:assert/strict';
import {record,buffer,u32,storedId} from '../bank-b4/inspect.mjs';
import {program,run,constant,output,perl,load,save,set} from './fixture.mjs';
const stdout=f=>Buffer.from(f.machine.stdout).toString();
const live=f=>{f.machine.advance(100_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);assert.equal(f.machine.done,false,f.machine.fault);};
const join=[{kind:91}];
const marked=values=>[{kind:53},...values.map((_,i)=>constant(i)),...join];
const interp=values=>[...values.map((_,i)=>constant(i)),{kind:28,operand:values.length}];
const quote=v=>v===null?'undef':typeof v==='number'?String(v):JSON.stringify(v);

for(const values of [[],[''],[1],['a',3,'z'],[null,-32768,0,32767],['0',null,'']])test(`interpolation concatenates ${JSON.stringify(values)} with no extra separator`,()=>{
  const f=program(values,[...interp(values),...output]);run(f);assert.equal(stdout(f),values.length?perl('print join("",'+values.map(quote).join(',')+');'):'');
});

for(const values of [[':'],[':',1],[':',1,2,3],['',1,null,2],[null,1,2],[-7,1,2],['::',null,'',0]])test(`join uses the marked separator and list ${JSON.stringify(values)}`,()=>{
  const f=program(values,[...marked(values),...output]);run(f);assert.equal(stdout(f),perl('print join('+values.map(quote).join(',')+');'));
});

for(const kind of [28,91])test(`string operation ${kind} keeps canonical false empty and ordinary zero as a digit`,()=>{
  const rows=[...(kind===91?[{kind:53},constant(0)]:[]),constant(1),{kind:39},constant(2),kind===91?{kind:91}:{kind:28,operand:2},...output];
  const f=program([':',null,0],rows);run(f);assert.equal(stdout(f),kind===91?':0':'0');
});

for(const [length,kind] of [[4095,28],[4096,28],[65535,28],[65536,28],[65537,28],[4097,91],[65537,91]])test(`operation ${kind} copies a ${length}-byte value and crosses output pages with the next piece`,()=>{
  const values=kind===28?[{length,byte:65},'Z']:[':',{length,byte:65},'Z'];
  const f=program(values,[...(kind===28?interp(values):marked(values)),...output],{pages:256});run(f);assert.equal(stdout(f),'A'.repeat(length)+(kind===91?':':'')+'Z');
});

test('a long separator is inserted only between items, with its full u32 length',()=>{
  const values=[{length:65537,byte:45},'A','B'];const f=program(values,[...marked(values),...output],{pages:256});run(f);assert.equal(stdout(f),'A'+'-'.repeat(65537)+'B');
});

test('join preserves outer MARK boundaries and does not consume a preceding value',()=>{
  const f=program(['before',':',1,2],[{kind:53},constant(0),{kind:53},constant(1),constant(2),constant(3),...join,{kind:2,flags:16},{kind:29},{kind:24}]);run(f);assert.equal(stdout(f),'before1:2');
});

test('a paged PV slice contributes only its selected bytes during interpolation',()=>{
  const before=`${load('0xE804')}\nCALL exec32_view\n${set('P32_OFFSET',65535)}\n${set('P32_COUNT',2)}\n${load('probe_literals')}\nCALL pv32_slice\nJP C,failed\n${save('0xE830')}\n${save('C32_VALUE')}
${load('probe_bindings')}\n${save('C32_BINDING')}\nLD HL,(X32_PAD_ID)\nLD DE,(X32_PAD_ID+2)\nCALL pad32_set\nJP C,failed\n${load('0xE830')}\nCALL sv32_release\nJP C,failed\nLD HL,12\nCALL exec32_map`;
  const f=program([{length:65537,byte:65},'Z'],[{kind:3,binding:0},constant(1),{kind:28,operand:2},...output],{bindingRows:[{name:'$s'}],before});run(f);assert.equal(stdout(f),'AAZ');
});

test('RVs stringify by stable full referent ID in both passes',()=>{
  const f=program([':'],[{kind:53},constant(0),{kind:53},{kind:80},{kind:62},{kind:91},...output],{highIds:true});run(f);
  const text=stdout(f);assert.match(text,/^ARRAY\(0x[0-9a-f]{8}\):ARRAY\(0x[0-9a-f]{8}\)$/);assert.equal(...text.split(':'));
});

for(const rows of [[{kind:28,operand:1}],[{kind:28,operand:65536}],[{kind:53},{kind:91}],[{kind:91}]])test(`invalid string argument range is rejected: ${JSON.stringify(rows)}`,()=>{
  const f=program([],rows);run(f,rows[0].kind===28?11:rows[0].kind===53?16:18);
});

test('result PV allocation failure releases the unpublished output buffer and converted pieces',()=>{
  const before=set('V32_NAMESPACE+4',0xFFFFFFFF);
  const f=program(['x'],[...interp(['x']),{kind:29}],{before});run(f,7);
});

test('failure during the copy pass releases the published result and keeps original stack owners',()=>{
  // First pass converts one PV, then result PV uses the final ID. A second
  // conversion cannot allocate; the result remains owned in EXTRA for cleanup.
  const before=set('V32_NAMESPACE+4',0xFFFFFFFE);
  const f=program(['x'],[...interp(['x']),{kind:29}],{before});live(f);assert.equal(f.memory.read(0xE820),7);
  const ctx=record(f,'X32_NAMESPACE',storedId(f,0xE804)),values=record(f,'V32_NAMESPACE',u32(ctx,8)),v=record(f,'VC_NAMESPACE',u32(values,8));assert.equal(u32(v),1);
  const original=record(f,'V32_NAMESPACE',u32(buffer(f,u32(v,8))));assert.equal(original[0],2);assert.equal(u32(original,4),2);run(f,7);
});

for(const pages of [64,128])test(`two copies of a 65,537-byte input use installed RAM capacity (${pages} pages)`,()=>{
  const f=program([{length:65537,byte:65}],[constant(0),constant(0),{kind:28,operand:2},...output],{pages});run(f,pages===64?1:0);assert.equal(stdout(f),pages===64?'':'A'.repeat(131074));
});
