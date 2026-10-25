import test from 'node:test';
import assert from 'node:assert/strict';
const {assembleSource,PerlComputer}=await import(process.env.BANK_TOOLS_URL??new URL('../../build/bank/tools.mjs',import.meta.url));

function machine(source,options={}){
  const assembled=assembleSource(source),m=new PerlComputer({...options,maxTstates:options.maxTstates??100000});
  for(const row of assembled.listing)for(let i=0;i<row.bytes.length;i++){
    const p=m.memory.locate(row.address+i);m.memory.load(p.page,p.offset,Uint8Array.of(row.bytes[i]));
  }
  return m;
}
const program=`ORG 0
DI
LD SP,0xFFFE
LD A,1
OUT (0xF5),A
LD B,20
loop: DJNZ loop
LD A,2
OUT (0xF5),A
LD A,9
OUT (0xF3),A
XOR A
OUT (0xF4),A
LD A,10
OUT (0xF3),A
XOR A
OUT (0xF4),A
LD A,65
OUT (0xF0),A
XOR A
OUT (0xF2),A
HALT`;
const state=m=>({result:m.result(),input:m.input.snapshot(),memory:m.memory.snapshot(),writes:[...m.writes]});
function until(m,predicate,budget,event){while(!m.done&&!predicate(m))m.advance(budget,event?undefined:predicate,event?predicate:undefined);}

for(const budget of [1,10,25000])for(const [name,predicate] of [
  ['compile',m=>m.phases.some(p=>p.phase===2)],['OP',m=>m.traceCount===2],
])test(`${name} event stop has the exact observed state with ${budget}-T-state slices`,()=>{
  const expected=machine(program),actual=machine(program);
  until(expected,predicate,budget,false);until(actual,predicate,budget,true);
  assert(predicate(actual));assert.deepEqual(state(actual),state(expected));
  // Event publication can occur inside OUT. Saving still needs the next
  // instruction boundary, and resumption must keep each write exactly once.
  const boundary=m=>m.cpu.getState().queueDepth===0;
  until(expected,boundary,budget,false);until(actual,boundary,budget,false);
  assert.deepEqual(actual.snapshot(),expected.snapshot());
  const restored=PerlComputer.restore(actual.snapshot());
  expected.run();actual.run();restored.run();
  assert.deepEqual(state(actual),state(expected));assert.deepEqual(state(restored),state(expected));
});

test('timeout has priority when an event is observed at the T-state limit',()=>{
  const probe=machine(program),predicate=m=>m.traceCount===1;until(probe,predicate,25000,false);
  const maxTstates=probe.cpu.getState().tstates;
  const expected=machine(program,{maxTstates}),actual=machine(program,{maxTstates});
  until(expected,predicate,25000,false);until(actual,predicate,25000,true);
  assert.equal(actual.termination,'timeout');assert.equal(actual.traceCount,1);
  assert.deepEqual(state(actual),state(expected));
});

for(const [name,source,options,termination] of [
  ['HALT','ORG 0\nHALT',{},'halt-without-exit'],
  ['timeout','ORG 0\nloop: JR loop',{maxTstates:70},'timeout'],
])test(`${name} without the requested event preserves termination`,()=>{
  const expected=machine(source,options),actual=machine(source,options),never=()=>false;
  until(expected,never,10,false);until(actual,never,10,true);
  assert.equal(actual.termination,termination);assert.deepEqual(state(actual),state(expected));
});

test('external bus observers and consuming I/O keep the exact path with event stops',()=>{
  const source=program.replace('LD B,20','IN A,(0x70)\nLD (0xE100),A\nLD B,20');
  const logs=[[],[]],reads=[0,0];
  const machines=logs.map((log,i)=>machine(source,{readIo:()=>++reads[i],observeBus:event=>log.push(event)}));
  const predicate=m=>m.traceCount===1;
  until(machines[0],predicate,10,false);until(machines[1],predicate,10,true);
  assert.deepEqual(reads,[1,1]);assert.deepEqual(logs[1],logs[0]);assert.deepEqual(state(machines[1]),state(machines[0]));
});

test('event predicates are called only after phase or OP publication',()=>{
  const actual=machine(program),events=[];
  while(!actual.done)actual.advance(10,undefined,m=>{events.push([m.phases.length,m.traceCount]);return false;});
  assert.deepEqual(events,[[1,0],[2,0],[2,1],[2,2]]);
});

test('events remain visible after trace truncation and repeated equal phase bytes',()=>{
  const source=program.replace('LD A,1\nOUT (0xF5),A','LD A,2\nOUT (0xF5),A');
  const expected=machine(source,{traceLimit:0}),actual=machine(source,{traceLimit:0});
  const secondCompile=m=>m.phases.filter(p=>p.phase===2).length===2;
  until(expected,secondCompile,25000,false);until(actual,secondCompile,25000,true);
  assert.deepEqual(state(actual),state(expected));
  const secondOp=m=>m.traceCount===2;
  until(expected,secondOp,25000,false);until(actual,secondOp,25000,true);
  assert.equal(actual.trace.length,0);assert.deepEqual(state(actual),state(expected));
});
