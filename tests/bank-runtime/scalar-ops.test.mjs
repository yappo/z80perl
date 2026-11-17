import test from 'node:test';
import assert from 'node:assert/strict';
import {kernelFixture as allocatorFixture} from '../bank-b4/kernel-fixture.mjs';
import {word} from '../bank-b4/fixture.mjs';
import {record,buffer,u32,storedId} from '../bank-b4/inspect.mjs';
import {options,load,save,set,init,finish,constant,output,perl,program,run} from './fixture.mjs';

for(const [kind,left,right,result] of [[7,32767,1,32768],[7,-32768,-1,-32769],[8,-32768,1,-32769],[8,1,-2,3],[9,300,300,90000],[9,-32768,-1,32768],[10,5,3,"1.66666666666667"],[10,-5,3,"-1.66666666666667"],[10,5,-3,"-1.66666666666667"],[10,-32768,-1,32768],[10,-32768,1,-32768],[10,32767,-32768,"-0.999969482421875"]])test(`runops executes managed arithmetic OP ${kind}: ${left}, ${right}`,()=>{
  const f=program([left,right],[constant(0),constant(1),{kind},...output]);run(f);assert.equal(Buffer.from(f.machine.stdout).toString(),String(result));assert.equal(f.machine.traceCount,6);
});

for(const [kind,left,right,expected] of [[17,1,1,'1'],[17,1,2,''],[18,1,2,'1'],[19,-32768,32767,'1'],[19,32767,-32768,''],[20,3,3,'1'],[21,32767,-32768,'1'],[22,-32768,32767,''],[22,3,3,'1'],[40,-32768,32767,'-1'],[40,32767,-32768,'1'],[40,3,3,'0']])test(`runops executes signed comparison OP ${kind}: ${left}, ${right}`,()=>{
  const f=program([left,right],[constant(0),constant(1),{kind},...output]);run(f);assert.equal(Buffer.from(f.machine.stdout).toString(),expected);
});

for(const [kind,value,expected] of [[11,null,'0'],[12,-32768,'32768'],[12,3,'-3'],[38,0,'1'],[38,1,''],[39,null,''],[39,0,'1']])test(`runops executes unary OP ${kind} with ${value}`,()=>{
  const f=program([value],[constant(0),{kind},...output]);run(f);assert.equal(Buffer.from(f.machine.stdout).toString(),expected);
});

for(const [kind,left,expected,short] of [[35,0,'0',true],[35,1,'7',false],[36,0,'7',false],[36,1,'1',true],[37,null,'7',false],[37,0,'0',true]])test(`runops short circuit OP ${kind} with ${left} preserves the selected value`,()=>{
  const f=program([left,7],[constant(0),{kind,jump:4},constant(1),{kind:49},...output],{highIds:true});run(f);assert.equal(Buffer.from(f.machine.stdout).toString(),expected);assert.equal(f.machine.traceCount,short?5:7);
  assert.ok(f.machine.trace.every(t=>t.id>=0x80010000));assert.equal(f.machine.trace.at(-1).id,0x80010006);
});

for(const value of [0,1])test(`runops select follows the ${value?'true':'false'} OP edge`,()=>{
  const f=program([value,10,20],[constant(0),{kind:48,jump:4},constant(1),{kind:49,next:5},constant(2),...output]);run(f);assert.equal(Buffer.from(f.machine.stdout).toString(),value?'10':'20');
});

test('runops prints several arguments in their original order and returns integer true',()=>{
  const f=program([12,34],[constant(0),constant(1),{kind:2,operand:2},{kind:2,operand:1},{kind:29},{kind:24}]);run(f);assert.equal(Buffer.from(f.machine.stdout).toString(),'12341');
});

test('runops DUP adds an owner, DISCARD releases it, and the context holds the unit until deletion',()=>{
  const f=program([123],[constant(0),{kind:62},{kind:2,operand:2},{kind:29},{kind:24}]);
  f.machine.advance(100_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);
  assert.equal(f.machine.done,false);assert.equal(u32(record(f,'U32_NAMESPACE',storedId(f,0xE800)),0),1);
  assert.equal(u32(record(f,'V32_NAMESPACE',storedId(f,f.symbols.PROBE_LITERALS)),4),1);
  run(f);assert.equal(Buffer.from(f.machine.stdout).toString(),'123123');
});

for(const [rows,error] of [[[constant(0),constant(1),{kind:10},...output],14],[[{kind:7}],11],[[constant(0),{kind:7}],11],[[constant(0)],15],[[{kind:0}],13],[[{kind:95}],13],[[{kind:257}],13],[[{kind:2,operand:65536}],11],[[{kind:2,operand:0}],16]])test(`runops error ${error} releases popped temporaries and retained context state (${JSON.stringify(rows)})`,()=>{
  const f=program([1,0],rows);run(f,error);assert.deepEqual(f.machine.stdout,[]);
});

test('a context rejects reentry and deletion while busy, then can be released',()=>{
  const f=program([],[{kind:24}],{before:`${load('0xE804')}\nCALL exec32_view\nLD A,1\nLD (X32_BUSY),A`,after:`${load('0xE804')}\nCALL exec32_delete\nOUT (0xF1),A\n${load('0xE804')}\nCALL exec32_view\nXOR A\nLD (X32_BUSY),A\nLD HL,12\nCALL exec32_map`});
  // before deliberately selected C; the public run call must restore that map.
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(f.memory.read(0xE820),12);assert.deepEqual(f.machine.stderr,[12]);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);
});

for(const [kind,left,right,expected] of [[41,'ab','ab','1'],[41,'ab','ac',''],[42,'ab','ac','1'],[43,'ab','abc','1'],[44,'ab','ab','1'],[45,'ac','ab','1'],[46,'abc','ab','1'],[47,'ab','abc','-1'],[47,'ac','ab','1'],[47,'ab','ab','0'],[41,12,'12','1'],[41,null,'','1']])test(`runops compares string operands with OP ${kind}: ${JSON.stringify(left)}, ${JSON.stringify(right)}`,()=>{
  const f=program([left,right],[constant(0),constant(1),{kind},...output]);run(f);assert.equal(Buffer.from(f.machine.stdout).toString(),expected);
});

test('string comparison reaches a differing byte beyond 64 KiB and distinguishes long prefix lengths',()=>{
  const f=program([{length:65537,byte:65},{length:65537,byte:65,tailByte:66}],[constant(0),constant(1),{kind:47},...output]);run(f);assert.equal(Buffer.from(f.machine.stdout).toString(),'-1');
});

test('concatenation converts operands and outputs the entire result across a 64 KiB boundary',()=>{
  const f=program([{length:65537,byte:65},-12],[constant(0),constant(1),{kind:27},...output]);run(f);assert.equal(Buffer.from(f.machine.stdout).toString(),'A'.repeat(65537)+'-12');
});

for(const [input,length] of [['',0],[-32768,6],[null,''],[{length:32768,byte:65},32768],[{length:65537,byte:65},65537]])test(`length preserves undef or returns the full length for ${JSON.stringify(input)}`,()=>{
  const f=program([input],[constant(0),{kind:88},...output]);run(f);assert.equal(Buffer.from(f.machine.stdout).toString(),String(length));
  if(typeof input!=='object'||input===null)assert.equal(perl(`my $x = ${input===null?'undef':JSON.stringify(input)}; print length $x;`),String(length));
});

test('length undef remains undefined when consumed by DEFINED, matching fixed Perl',()=>{
  const f=program([null],[constant(0),{kind:88},{kind:39},...output]);run(f);assert.equal(Buffer.from(f.machine.stdout).toString(),perl('my $x; print defined(length $x);'));
});

test('a numeric string used in arithmetic converts without leaving owners behind',()=>{
  const f=program(['1',2],[constant(0),constant(1),{kind:7},...output]);run(f);assert.equal(Buffer.from(f.machine.stdout).toString(),"3");
});

for(const [left,right,flags] of [[1,1,128],[1,2,129]])test(`dynamic comparison result keeps readonly and false-string flags ${flags}`,()=>{
  const f=program([left,right],[constant(0),constant(1),{kind:17}]);
  f.machine.advance(100_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);
  assert.equal(f.machine.done,false);assert.equal(f.memory.read(0xE820),15);
  const ctx=record(f,'X32_NAMESPACE',storedId(f,0xE804),16),stack=record(f,'V32_NAMESPACE',u32(ctx,8)),vector=record(f,'VC_NAMESPACE',u32(stack,8));
  // Read-only observer follows the stack vector's backing buffer.
  const resultId=u32(buffer(f,u32(vector,8))),result=record(f,'V32_NAMESPACE',resultId);
  assert.equal(result[0],1);assert.equal(result[1],flags);assert.equal(u32(result,4),1);
  run(f,15);
});

test('two executions retain independent stacks and program positions for one compiled unit',()=>{
  const f=program([7],[constant(0),...output],{before:`${load('0xE800')}\nCALL exec32_new\nJP C,failed\n${save('0xE808')}\nCALL exec32_run\nJP C,failed`,after:`${load('0xE808')}\nCALL exec32_delete\nJP C,failed`});
  run(f);assert.equal(Buffer.from(f.machine.stdout).toString(),'77');assert.equal(f.machine.traceCount,8);
});

test('restarting a failed execution reports its recorded error without skipping the failed OP',()=>{
  const f=program([7],[{kind:7},constant(0),...output],{after:`${load('0xE804')}\nCALL exec32_run\nOUT (0xF1),A`});
  run(f,11);assert.deepEqual(f.machine.stdout,[]);assert.deepEqual(f.machine.stderr,[11]);assert.equal(f.machine.traceCount,1);
});

for(const namespace of ['VC_NAMESPACE','V32_NAMESPACE','X32_NAMESPACE'])test(`context creation rolls back unit ownership and unpublished allocations when ${namespace} is exhausted`,()=>{
  const f=allocatorFixture(`${init}\nCALL unit32_new\nJP C,failed\n${save('0xE800')}
LD HL,(MM_FREE_COUNT)\nLD (0xE820),HL\n${set(namespace+'+4',0)}
${load('0xE800')}\nCALL exec32_new\nLD (0xE824),A\nLD HL,(MM_FREE_COUNT)\nLD (0xE822),HL
live:\nNOP\n${load('0xE800')}\nCALL unit32_release\nJP C,failed\n${finish}`,options);
  f.machine.advance(100_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);
  assert.equal(f.machine.done,false);assert.equal(f.memory.read(0xE824),7);assert.equal(word(f.memory,0xE820),word(f.memory,0xE822));
  assert.equal(u32(record(f,'U32_NAMESPACE',storedId(f,0xE800)),0),1);assert.equal(f.memory.mapping[12],12);
  f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);
});
