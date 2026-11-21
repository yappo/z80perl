import test from 'node:test';
import assert from 'node:assert/strict';
import {sourceLocation} from '../../web/source-location.mjs';
import {ExecutionSession,imageText,image,metadata,source,run,createDisplayReader,locateCode,s} from './fixture.mjs';

test('display limits bound walks and bytes for huge lengths and partially published directories',async()=>{
  const a=await ExecutionSession.create(metadata,imageText,[source('my @a=(1,2,3);print @a;')]);const r=run(a);
  const memory=a.machine.memory,vector=r.vectors.find(v=>v.length>0);assert(vector);
  const reader=createDisplayReader(memory,s);const rec=reader.record('VC',vector.id);assert(rec);
  const bytes=rec.bytes.slice();bytes.fill(255,0,8);memory.load(rec.page,rec.offset,bytes);
  const bounded=createDisplayReader(memory,s,{maxBytes:4096,maxSteps:256,maxRows:8});const v=bounded.vector(vector.id);
  assert(v===null||v.rows.length<=8);assert(bounded.stats().bytesRead<=4096);
  // A directory under construction can point back to itself. Observe a
  // bounded partial result without allocating memory from its purported size.
  const root=memory.peekPhysical(14,s.VC_NAMESPACE&4095,4),page=root[0]+root[1]*256,offset=root[2]+root[3]*256;
  memory.load(page,offset,root);
  const observed=a.observe({maxBytes:16384,maxSteps:512,maxRows:8});assert(observed.issues.length>0);assert(observed.observationBudget.bytesRead<=16384);
});

test('symbols are resolved from the selected physical page, including every duplicated I/O helper',async()=>{
  const a=await ExecutionSession.create(metadata,imageText,[source('')]);const memory=a.machine.memory;
  for(const section of image.kernel.sections)for(const name of ['MM_MAP5','MM_GET5']){
    const address=section.codeSymbols[name];assert(Number.isInteger(address));
    const page=section.firstPage+((address-section.origin)>>>12),window=address>>>12;
    memory.output(0x80+window*2,page&255);memory.output(0x81+window*2,page>>>8);
    const result=locateCode(image,memory,address);assert.equal(result.symbol,name);assert.equal(result.page,page);assert.equal(result.displacement,0);
  }
});

test('raw CPU and physical views agree through mappings and do not remap',async()=>{
  const a=await ExecutionSession.create(metadata,imageText,[source('print 3;')]);run(a,'compile');
  const map=a.machine.memory.mapping,cpu=a.observe({raw:{kind:'cpu',address:0x2000}}),physical=a.observe({raw:{kind:'physical',page:map[2],offset:0}});
  assert.deepEqual(cpu.rawMemory.bytes,physical.rawMemory.bytes);assert.deepEqual(a.machine.memory.mapping,map);
  assert(cpu.capacity.codeBytes>0&&cpu.capacity.tableBytes>0);assert(cpu.ops.every(o=>Number.isInteger(o.page)&&Number.isInteger(o.id)&&o.unit===cpu.selectedUnit.id));
  for(const row of cpu.namespaces)assert.equal(row.recordBytes,row.count*({U32:128,FN32:64,T32:64}[row.space]??32));
});

test('absent OP locations, collected OP slots and anonymous names are valid display states',async()=>{
 for(const [code,out] of [['print "";',''],['my $f=sub{1};print $f->();','1'],['my $s="";print $s;',''],['print 1+2;','3']]){
  const a=await ExecutionSession.create(metadata,imageText,[source(code)]),r=run(a);
  assert.equal(r.status,'normal');assert.equal(r.stdout,out);assert.deepEqual(r.issues,[]);
  assert(r.ops.every(o=>o.id>0));
  if(code.includes('sub{'))assert.equal(r.functions[0].name,'(anonymous)');
 }
});

test('a missing nonzero location still produces an observation issue',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source('print 3;')]),r=run(a);
 assert.deepEqual(r.issues,[]);
 const op=r.ops[0];a.machine.memory.load(op.page,op.offset+20,Uint8Array.of(255,255,255,255));
 const observed=a.observe();assert(observed.issues.includes('Managed ID is not published'));
 assert.equal(observed.stdout,r.stdout);assert.equal(observed.status,r.status);
});

test('continuous compilation follows the newest published OP beyond the row limit',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source('print 1+2;\n'.repeat(12))],{sliceTstates:250000});
 const positions=new Set();
 a.start('compile');
 while(a.status==='running'){
  a.advance();
  if(a.machine.phase!==1)continue;
  const r=a.observe({followOp:true,maxRows:4}),op=r.latestCompiledOp;
  assert.equal(r.activeOp,null);
  if(!op)continue;
  assert.deepEqual(op,r.ops.at(-1));
  assert.equal(op.unit,r.selectedUnit.id);
  assert(r.ops.length<=4);
  if(op.ownerSlot>=4)positions.add(op.ownerSlot);
 }
 assert(positions.size>=2);
 const all=a.observe(),last=all.ops.at(-1);
 assert.equal(a.observe({followOp:true,maxRows:4}).latestCompiledOp.id,last.id);
 const pinned=a.observe({unitId:last.unit,followOp:true,maxRows:4});
 assert.equal(pinned.latestCompiledOp,null);
 assert(pinned.ops.every(op=>op.ownerSlot<4));
 // Model an observation during publication. Even if a whole window is
 // empty or unfinished, the last complete OP must still be available.
 for(const op of all.ops.filter(op=>op.ownerSlot>=last.ownerSlot-3)){
  a.memory.load(op.page,op.offset,new Uint8Array(2));
 }
 const previous=all.ops.findLast(op=>op.ownerSlot<last.ownerSlot-3);
 assert.equal(a.observe({followOp:true,maxRows:4}).latestCompiledOp.id,previous.id);
});

test('OP following includes the stopped instruction beyond the row limit and across module calls',async()=>{
 const sources=[source('use A ();my $n=0;while($n<2){print A::f(++$n);}print "done";'),{...source('package A;sub f{$_[0]+1}1;','lib/A.pm'),kind:'module'}];
 const a=await ExecutionSession.create(metadata,imageText,sources);
 let steps=0,foreign=false,truncated=false,returned=false,mainUnit=null;
 while(!a.machine.done&&steps++<150){
  a.start('op');while(a.status==='running')a.advance();
  const mapping=[...a.memory.mapping],cpu=a.machine.cpu.getState();
  const r=a.observe({followOp:true,maxRows:4});
  assert.deepEqual(a.memory.mapping,mapping);assert.deepEqual(a.machine.cpu.getState(),cpu);
  if(!r.execution?.currentOp)continue;
  const current=r.ops.find(o=>o.id===r.execution.currentOp);assert(current,JSON.stringify({steps,current:r.execution.currentOp,issues:r.issues}));
  assert.equal(current.unit,r.execution.unit);assert.equal(r.selectedUnit.id,r.execution.unit);assert(r.ops.length<=4);
  assert.deepEqual(r.activeOp,current);
  const location=sourceLocation(r,sources);assert.equal(location.name,r.selectedUnit.name);assert.equal(location.line,current.line);
  assert.equal(sources[location.sourceIndex].name,r.selectedUnit.name);
  if(r.selectedUnit.name==='case.pl'){mainUnit=r.selectedUnit.id;if(foreign)returned=true;}
  else if(mainUnit){foreign=true;const manual=a.observe({unitId:mainUnit});assert.equal(manual.selectedUnit.id,mainUnit);assert.deepEqual(sourceLocation(manual,sources),location);}
  if(r.issues.includes('OP display limit reached'))truncated=true;
 }
 assert.equal(a.status,'normal');assert.equal(a.observe().stdout,'23done');assert(foreign&&returned&&truncated);
});

// Pauses may catch a class buffer ID before its descriptor is published.
test('an unavailable class name reports a partial observation without throwing',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source('my $x=bless {},"Example";print 7;')]);
 run(a,'compile');let object;
 // M35 shutdown removes object references. Inspect the living object at an
 // OP boundary rather than requiring it to survive global destruction.
 for(let step=0;step<30&&!object;step++)object=run(a,'op').values.find(v=>v.className==='Example');
 assert(object);assert.equal(a.status,'paused');
 a.memory.load(object.page,object.offset+24,Uint8Array.of(255,255,255,255));
 const observed=a.observe();assert.equal(observed.values.find(v=>v.id===object.id).className,null);
 assert(observed.issues.includes('Managed ID is not published'));assert.equal(observed.status,'paused');
});
