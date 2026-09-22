import test,{after} from 'node:test';
import assert from 'node:assert/strict';
import {execute,save,abi} from './helpers.mjs';
function checkGraph(o){
 const seen=new Set();
 function siblings(id){while(id){assert.ok(!seen.has(id),'tree has no shared/cyclic nodes');seen.add(id);const op=o.ops[id-1];assert.ok(op);siblings(op.child);id=op.sibling;}}
 siblings(o.root);assert.equal(seen.size,o.opCount);
 assert.equal(o.traceTruncated,false);
 for(let i=0;i<o.trace.length-1;i++){const op=o.ops[o.trace[i].id-1],next=o.trace[i+1].id;assert.ok(op.kind===abi.OP_COND_EXPR?[op.trueNext,op.falseNext].includes(next):op.next===next,`${op.id} -> ${next}`);}
 assert.equal(o.ops[o.trace.at(-1).id-1].next,0);
}
test('while creates a cyclic execution path and an acyclic complete tree',()=>{
 const {o}=execute('loop-graph','my $n=0;while($n<2){$n++}print $n;',{stdout:'2'});
 assert.deepEqual(o.ops.map(p=>[p.id,p.kind,p.next,p.child,p.sibling,p.operand]),[
  [1,1,2,0,0,1],[2,5,3,1,9,257],
  [3,3,4,0,4,257],[4,1,5,0,0,2],[5,19,9,3,7,0],
  [6,13,8,0,8,257],[7,15,6,6,10,1],[8,16,3,0,0,0],
  [9,23,7,5,12,10],[10,24,11,0,0,0],[11,3,12,0,0,257],[12,2,0,11,0,1]]);
 assert.equal(o.root,2);assert.equal(o.entry,1);
 assert.deepEqual(o.trace.map(t=>t.id),[1,2,3,4,5,9,7,6,8,3,4,5,9,7,6,8,3,4,5,9,10,11,12]);
 checkGraph(o);
});
test('nested if and while connect their own exits and back edges',()=>{
 for(const [source,stdout] of [
  ['my $i=0;while($i<3){if($i==1){my $j=2;while($j){print $j;$j--;}}else{print $i;}$i++;}print $i;','02123'],
  ['my $i=0;while($i<2){my $j=2;while($j){if($j==1){print $i;}$j--;}$i++;}print $i;','012'],
  ['while(0){}if(1){while(0){}print 1;}','1']]){
  const {o}=execute('nested-graph',source,{stdout});checkGraph(o);assert.equal(o.scopeBytes,0);
 }
});
test('condition and body counts include the final false check',()=>{
 for(const n of [0,1,3]){
  const {o}=execute('condition-count-'+n,`my $i=0;while($i<${n}){$i++;}`);
  const count=kind=>o.trace.filter(t=>o.ops[t.id-1].kind===kind).length;
  assert.equal(count(abi.OP_COND_EXPR),n+1);assert.equal(count(abi.OP_LT),n+1);
  assert.equal(count(abi.OP_ENTER),n);assert.equal(count(abi.OP_LEAVE),n);checkGraph(o);
 }
});
after(()=>save('graph'));
