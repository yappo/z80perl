import test from 'node:test';
import assert from 'node:assert/strict';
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
    const page=section.firstPage+(address-0x2000>>>12),window=address>>>12;
    memory.output(0x80+window*2,page&255);memory.output(0x81+window*2,page>>>8);
    const result=locateCode(image,memory,address);assert.equal(result.symbol,name);assert.equal(result.page,page);assert.equal(result.displacement,0);
  }
});

test('raw CPU and physical views agree through mappings and do not remap',async()=>{
  const a=await ExecutionSession.create(metadata,imageText,[source('print 3;')]);run(a,'compile');
  const map=a.machine.memory.mapping,cpu=a.observe({raw:{kind:'cpu',address:0x2000}}),physical=a.observe({raw:{kind:'physical',page:map[2],offset:0}});
  assert.deepEqual(cpu.rawMemory.bytes,physical.rawMemory.bytes);assert.deepEqual(a.machine.memory.mapping,map);
  assert(cpu.capacity.codeBytes>0&&cpu.capacity.tableBytes>0);assert(cpu.ops.every(o=>Number.isInteger(o.page)&&Number.isInteger(o.id)&&o.unit===cpu.selectedUnit.id));
  for(const row of cpu.namespaces)assert.equal(row.recordBytes,row.count*({U32:64,FN32:64,T32:16}[row.space]??32));
});
