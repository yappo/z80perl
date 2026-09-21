import test,{after} from 'node:test';
import assert from 'node:assert/strict';
import {execute,save,abi} from './helpers.mjs';
function checkGraph(o){
 const visited=new Set();
 function siblings(id){while(id){assert.ok(!visited.has(id),'node occurs once in tree');visited.add(id);const op=o.ops[id-1];assert.ok(op);siblings(op.child);id=op.sibling;}}
 siblings(o.root);assert.equal(visited.size,o.opCount,'tree contains every instruction including joins');
 for(let i=0;i<o.trace.length-1;i++){const op=o.ops[o.trace[i].id-1],next=o.trace[i+1].id;assert.ok(op.kind===abi.OP_COND_EXPR?[op.trueNext,op.falseNext].includes(next):op.next===next,`${op.id} -> ${next}`);}
 const last=o.ops[o.trace.at(-1).id-1];assert.equal(last.next,0);
}
test('true and false control edges are separate from tree child/sibling edges',()=>{
 const {o}=execute('branch-graph','if($n){$g=1}else{$g=2}print $g;',{stdout:'2'});
 assert.deepEqual(o.ops.map(p=>[p.id,p.kind,p.next,p.child,p.sibling,p.operand]),[
  [1,4,10,0,4,385],[2,1,3,0,0,1],[3,6,5,2,5,386],[4,15,2,3,8,1],[5,16,11,0,0,0],
  [6,1,7,0,0,2],[7,6,9,6,9,386],[8,15,6,7,11,2],[9,16,11,0,0,0],
  [10,23,4,1,13,8],[11,24,12,0,0,0],[12,4,13,0,0,386],[13,2,0,12,0,1]]);
 assert.equal(o.entry,1);assert.equal(o.root,10);assert.deepEqual(o.trace.map(t=>t.id),[1,10,8,6,7,9,11,12,13]);checkGraph(o);
});
test('each elsif route and nested block produces a consistent complete tree and chosen trace',()=>{
 for(const n of [-1,0,1,2]){
 const {o}=execute('route-'+n,`my $n=${n};if($n<0){print 'A'}elsif($n==0){if('0'){print 'X'}else{print 'B'}}elsif($n==1){print 'C'}else{print 'D'}print 'Z';`,{stdout:({[-1]:'A',0:'B',1:'C',2:'D'})[n]+'Z'});
 checkGraph(o);assert.equal(o.scopeBytes,0);assert.ok(o.scopeHighWaterBytes<=4);
 }
});
test('all parsing happens before the first OP, and skips never materialize globals',()=>{
 const {r,o}=execute('parse-before-run',"if(0){$unused=1;}elsif(1){print 'yes'}else{$other++;}",{stdout:'yes'});
 const start=r.phases.find(p=>p.phase===2).tstates;assert.ok(o.tokens.every(t=>t.tstates<start));assert.ok(o.reductions.every(t=>t.tstates<start));
 assert.ok(o.globals.every(g=>!g.materialized&&g.value.tag===0));assert.equal(o.temporaryHighWater,0);checkGraph(o);
});
after(()=>save('graph'));
