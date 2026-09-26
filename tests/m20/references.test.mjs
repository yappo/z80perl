import test,{after} from 'node:test';
import fs from 'node:fs';
import assert from 'node:assert/strict';
import {execute,comparePerl,observations,ownershipInvariant,image,abi} from './helpers.mjs';
import {ExecutionSession} from '../../build/m20/session.mjs';
const cases=JSON.parse(fs.readFileSync('tests/m20/reference-data-cases.json'));
for(const c of cases)test('data reference: '+c.name,()=>{assert.equal(c.status,0);execute(c.name,c.source,{stdout:c.stdout});comparePerl(c.name,c.source,c.stdout);});
for(const name of ['array-sharing','nested-release','mutual-cycle-break','scalar-cycle-break','arg-missing-hash','array-element-held','code-ref','assign-hash'])test('reference ownership at every OP: '+name,()=>{
 const c=cases.find(c=>c.name===name);const session=new ExecutionSession({stage:'M20',symbols:abi,origin:image.origin,entry:image.entry},image.binary,c.source);let n=0;
 do{session.start('op');while(session.status==='running')session.advance();const o=session.snapshot();if(o.phase>=2){ownershipInvariant(o,o.valueStack);n++;}}while(session.status==='paused');
 assert.equal(session.snapshot().stdout,c.stdout);assert.equal(session.status,'normal');assert.ok(n>0);
});
after(()=>fs.writeFileSync('build/m20/references-observations.json',JSON.stringify(observations,null,2)+'\n'));
for(const n of [10,100,1000])test('nested references release on every iteration: '+n,()=>{
 const source=`my $n=0;while($n<${n}){my $r={x=>[1,2]};my $copy=$r;$copy->{x}->[0]++;$n++;}print $n;`;
 const {o}=execute('reference-plateau-'+n,source,{stdout:String(n),traceLimit:0,maxTstates:600000000});
 assert.equal(o.pool.live,1);assert.equal(o.heap.used,0);comparePerl('reference-plateau-'+n,source,String(n));
});
for(const n of [10,50,100,150])test('deep acyclic reference release: '+n,()=>{
 const source=`{my $r=1;my $n=0;while($n<${n}){$r=[$r];$n++;}}`;
 const {o}=execute('reference-depth-'+n,source,{traceLimit:0,maxTstates:100000000,...(n>=100?{code:8,message:'Z80 runtime error'}:{})});
 if(n<100){assert.equal(o.pool.live,0);assert.equal(o.heap.used,0);comparePerl('reference-depth-'+n,source,'');}
 assert.ok(o.cpuHighWaterBytes<2046);
});
for(const [name,source,live]of [
 ['uncut-array-cycle','{my $r=[];$r->[0]=$r;}',2],
 ['uncut-scalar-cycle','{my $x;$x=\\$x;}',1],
 ['cut-array-cycle','{my $r=[];$r->[0]=$r;$r->[0]=undef;}',0],
 ['cut-mutual-cycle','{my $a=[];my $b={};$a->[0]=$b;$b->{a}=$a;delete $b->{a};}',0],
])test('cycle ownership: '+name,()=>{const{o}=execute(name,source);assert.equal(o.pool.live,live);if(!live)assert.equal(o.heap.used,0);});
for(const source of ['my $r=[];print $r->{x};','my $r={};print $r->[0];','my $r=[];print $$r;','my $r=3;print $r->[0];','my $r="name";print $$r;'])test('type mismatch rejects: '+source,()=>execute('reference-type',source,{code:5,message:'Z80 reference type error'}));
test('RV stringification uses referent identity and interpolation preserves the reference',()=>{
 const {o}=execute('reference-text','my $x=3;my $r=\\$x;print $r," / $r",ref $r;',{stdout:'SCALAR(0xd000) / SCALAR(0xd000)SCALAR'});assert.equal(o.pads.find(p=>p.name==='$r').value.tag,8);
});

for(const source of ['my $r=[[1]];print $r->[0][0];','my $r={x=>{y=>1}};print $r->{x}{y};','my $x;print \\(1,2);'])test('reject deferred reference syntax: '+source,()=>{
 const session=new ExecutionSession({stage:'M20',symbols:abi,origin:image.origin,entry:image.entry},image.binary,source);session.start();while(session.status==='running')session.advance();const o=session.snapshot();assert.equal(o.status,'abnormal');assert.equal(o.traceCount,0);
});
test('data reference pool capacity stops without adjacent writes',()=>{
 const {o}=execute('reference-pool-capacity','my $r=1;my $n=0;while($n<600){$r=[$r];$n++;}',{code:36,message:'Z80 SV pool capacity error',traceLimit:0,maxTstates:300000000});assert.equal(o.pool.highWater,512);
});

test('phase 4 table/code bytes are not runtime SV/heap objects',()=>{
 const session=new ExecutionSession({stage:'M20',symbols:abi,origin:image.origin,entry:image.entry},image.binary,'my $r=[1,2];');
 session.start('compile');session.machine.advance(20000000,m=>m.phase===4);
 const parsing=session.snapshot();assert.equal(parsing.phase,4);assert.equal(parsing.pool.live,0);assert.deepEqual(parsing.dynamicSVs,[]);assert.deepEqual(parsing.heap.blocks,[]);assert.deepEqual(parsing.references,[]);
 while(session.status==='running')session.advance();const ready=session.snapshot();assert.equal(ready.status,'paused');assert.equal(ready.phase,2);assert.equal(ready.pool.live,0);assert.deepEqual(ready.dynamicSVs,[]);assert.deepEqual(ready.heap.blocks,[{address:abi.HEAP_BASE,payload:abi.HEAP_BASE+4,size:abi.HEAP_CAPACITY,refcount:0}]);
});
