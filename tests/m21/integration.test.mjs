import test,{after} from 'node:test';
import fs from 'node:fs';
import assert from 'node:assert/strict';
import {execute,observations,validateLayout,image,abi} from '../../tools/m20/observe.mjs';
import {ownershipInvariant} from '../m20/helpers.mjs';
import {ExecutionSession} from '../../build/m20/session.mjs';
import {reference} from '../../tools/m21/reference.mjs';
fs.mkdirSync('build/m21',{recursive:true});
const comparisons=[],steps=[],lifetime=[];
const examples=[
 ['records','item:Perl, item:Z80, item:OP\nsum=28; count=3\nshared=13\n'],
 ['accessor-closure','1\n7\n20\n'],
 ['lifetime','7:8\n']
];
for(const [name,stdout] of examples){
 const source=fs.readFileSync('examples/m21/'+name+'.pl','utf8');
 test('integrated output and regions: '+name,()=>{
  validateLayout();
  const {o}=execute(name,source,{expected:{stdout,stderr:'',exitCode:0,termination:'normal'},full:true,maxTstates:100000000,traceLimit:128});
  ownershipInvariant(o,[]);
  const p=reference(source);assert.deepEqual(p,{status:0,stdout,stderr:''});comparisons.push({name,source,...p});
 });
 test('every OP ownership and guest parser: '+name,()=>{
  const s=new ExecutionSession({stage:'M20',symbols:abi,origin:image.origin,entry:image.entry},image.binary,source);
  s.start('compile');while(s.status==='running')s.advance();
  const c=s.snapshot();assert.equal(s.status,'paused');assert.equal(c.pool.live,0);assert.equal(c.heap.used,c.codes.length*8);ownershipInvariant(c,[]);assert.ok(c.ops.length>0);assert.ok(c.tokens.length>0);assert.ok(c.reductions.length>0);
  let checked=0,listFrameOps=0,callFrameOps=0;const kinds=new Set();
  do{
   s.start('op');while(s.status==='running')s.advance();const o=s.snapshot();
   ownershipInvariant(o,o.valueStack);checked++;
   if(o.loops.frames.some(f=>f.listOperator))listFrameOps++;
   if(o.calls.depth)callFrameOps++;
   for(const op of o.ops)kinds.add(op.kind);
  }while(s.status==='paused');
  const o=s.snapshot();assert.equal(s.status,'normal');assert.equal(o.stdout,stdout);assert.equal(o.calls.depth,0);assert.equal(o.loops.depth,0);assert.equal(o.scopeBytes,0);assert.ok(checked>20);assert.ok(callFrameOps>0);
  steps.push({name,checked,listFrameOps,callFrameOps,opKinds:[...kinds].sort((a,b)=>a-b),compile:{ops:c.opCount,pool:c.pool.live,heap:c.heap.used,tokens:c.tokens.length,reductions:c.reductions.length},final:{pool:o.pool,heapUsed:o.heap.used,callDepth:o.calls.depth,loopDepth:o.loops.depth}});
 });
}
for(const n of [10,100,300])test('integrated lifetime plateau '+n,()=>{
 const source=fs.readFileSync('examples/m21/lifetime.pl','utf8').replace('$i < 10','$i < '+n);
 const {o,entry}=execute('lifetime-'+n,source,{expected:{stdout:'7:8\n',stderr:'',exitCode:0,termination:'normal'},maxTstates:1000000000,traceLimit:0});
 ownershipInvariant(o,[]);assert.equal(o.pool.live,1);assert.equal(o.heap.used,8); // Named sub owns one CODE buffer.
 assert.equal(o.loops.depth,0);assert.equal(o.calls.depth,0);
 const p=reference(source);assert.deepEqual(p,{status:0,stdout:o.stdout,stderr:''});comparisons.push({name:'lifetime-'+n,source,...p});
 lifetime.push({n,tstates:o.tstates,poolPeak:o.pool.highWater,poolFinal:o.pool.live,heapPeak:o.heap.highWater,heapFinal:o.heap.used,cpu:entry.used.cpu});
});
test('warning and die retain terminal diagnostic state in nested execution',()=>{
 const source='sub f {warn "checkpoint\\n";die "hello";}my @r=map {f($_)} sort {$a<=>$b} (2,1);print "BAD";';
 const {o}=execute('integrated-die',source,{expected:{stdout:'',stderr:'checkpoint\nhello at case.pl line 1.\n',exitCode:35,termination:'abnormal'},full:true});
 assert.equal(o.calls.depth,1);assert.equal(o.loops.depth,1); // Terminal die preserves diagnostic state (M12/M20 contract).
 const p=reference(source);assert.notEqual(p.status,0);assert.equal(p.stdout,o.stdout);assert.equal(p.stderr,o.stderr);comparisons.push({name:'integrated-die',source,...p});
});
after(()=>{
 if(lifetime.length===3)for(const row of lifetime.slice(1)){assert.equal(row.poolPeak,lifetime[0].poolPeak);assert.equal(row.heapPeak,lifetime[0].heapPeak);}
 fs.writeFileSync('build/m21/integration.json',JSON.stringify({runtime:'ABI '+abi.ABI_VERSION,observations,comparisons,steps,lifetime},null,2)+'\n');
});
