import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession, metadata, imageText, source, run} from './fixture.mjs';
import {inspectOp} from '../../web/op-inspection.mjs';
import {explainOp} from '../../web/op-guide.mjs';
import {opName} from '../../web/op-name.mjs';

test('the console explains each named OP, including flag-dependent forms',()=>{
  for (let kind=1;opName({kind})!=='?';kind++) {
    const name=opName({kind});
    assert.notEqual(explainOp(name,0),explainOp('?',0),name);
  }
  assert.match(explainOp(opName({kind:89,flags:1}),1),/後ろ/);
  assert.match(explainOp('APOP',1),/shift/);
  assert.match(explainOp('APOP',0),/pop/);
  assert.match(explainOp('JOIN',0),/合流/);
});

test('inspection shows source operands and only the active OP’s pre-execution values',async()=>{
  const session=await ExecutionSession.create(metadata,imageText,[source('my $a=2; print $a+3,"foo\\n";')]);
  const compiled=run(session,'compile');
  const find=(r,name)=>r.ops.find(o=>opName(o)===name);
  const add=find(compiled,'ADD'), print=find(compiled,'PRINT');
  const details=(op,r)=>inspectOp(session,op,r.tstates);
  assert.deepEqual(details(add,compiled).expressions,['$a','3']);
  assert.deepEqual(details(print,compiled).expressions,['ADD (#'+add.id+')','"foo\\n"']);
  assert.equal(details({...add,unit:add.unit+100},compiled),null);
  assert.equal(details({...add,operand:add.operand+1},compiled),null);
  assert.equal(details(add,compiled).active,false);
  const seen=new Set();
  for(let i=0;i<22;i++){
    const r=run(session,'op');
    if(r.status!=='paused') {assert.equal(r.stdout,'5foo\n');break;}
    const op=r.activeOp, name=opName(op);
    seen.add(name);
    const before=[session.machine.bankWrites,session.machine.memoryWrites,r.tstates];
    const d=details(op,r);
    assert.equal(d.active,true);
    if(name==='ADD') {
      assert.deepEqual(d.inputs,[['左辺','2'],['右辺','3']]);
      assert.equal(details(print,r).active,false);
      assert.equal(inspectOp(session,op,r.tstates-1).active,false);
    }
    if(name==='DECLARE') assert.deepEqual(d.inputs,[['初期値','2']]);
    if(name==='PADSV') assert.deepEqual(d.fields,[['変数','$a'],['実行直前の変数の値','2']]);
    if(name==='PRINT') assert.deepEqual(d.inputs,[['出力する値 1','5'],['出力する値 2','"foo\\n"']]);
    assert.deepEqual([session.machine.bankWrites,session.machine.memoryWrites,session.machine.cpu.getState().tstates],before);
  }
  for(const name of ['CONST','DECLARE','PADSV','ADD','PRINT']) assert.ok(seen.has(name),name);
  assert.equal(session.status,'normal');
});

test('long argument lists and strings are bounded without changing their order',async()=>{
  const literal='x'.repeat(170);
  const session=await ExecutionSession.create(metadata,imageText,[source('print "'+literal+'",1,2,3,4,5,6,7;')]);
  for(let i=0;i<24;i++){
    const r=run(session,'op');
    assert.equal(r.status,'paused');
    if(opName(r.activeOp)!=='PRINT')continue;
    const {inputs}=inspectOp(session,r.activeOp,r.tstates);
    assert.equal(inputs[0][1],JSON.stringify(literal.slice(0,120))+'…');
    assert.deepEqual(inputs.slice(1).map(pair=>pair[1]),['1','2','3','4','5','2 個']);
    return;
  }
  assert.fail('PRINT was not reached');
});

test('shift displays the argument array and preserves the full 64-bit value',async()=>{
  const session=await ExecutionSession.create(metadata,imageText,[source('our $n=9007199254740993; sub f { shift } print f($n);')]);
  const integer='9007199254740993';
  const seen=[];
  for(let i=0;i<34;i++){
    const r=run(session,'op');
    if(r.status!=='paused') {assert.equal(r.stdout,integer);break;}
    const op=r.activeOp, name=opName(op);
    if(!['ENTERSUB','AVREF','APOP','PRINT'].includes(name))continue;
    const d=inspectOp(session,op,r.tstates);
    seen.push(name);
    if(name==='ENTERSUB') assert.deepEqual(d.fields,[['関数名','f']]);
    if(name==='AVREF') assert.deepEqual(d.fields,[['変数','@_'],['この呼び出しの引数','['+integer+']']]);
    if(name==='APOP') {
      assert.match(explainOp(name,op.flags),/shift/);
      assert.deepEqual(d.inputs,[['対象の配列','['+integer+']']]);
    }
    if(name==='PRINT') assert.deepEqual(d.inputs,[['出力する値 1',integer]]);
  }
  assert.deepEqual(seen,['ENTERSUB','AVREF','APOP','PRINT']);
  assert.equal(session.status,'normal');
});
