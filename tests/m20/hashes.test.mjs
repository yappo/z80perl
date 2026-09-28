import test,{after} from 'node:test';import assert from 'node:assert/strict';import fs from 'node:fs';
import {execute,comparePerl,save,ownershipInvariant,image,abi,word,observations} from './helpers.mjs';
import {runSource,inspectResult} from '../../build/m20/tools.mjs';
const cases=JSON.parse(fs.readFileSync('tests/m20/hash-reference-cases.json'));
for(const c of cases.filter(c=>c.status===0))test('hash: '+c.name,()=>{assert.equal(c.status,0);assert.equal(c.stderr,'');execute(c.name,c.source,{stdout:c.stdout});comparePerl(c.name,c.source,c.stdout);});
for(const name of ['delete-retained','replace-retained','alias-arg-write','values-alias','keys-copy','deferred-key','arg-deferred-reset','arg-delete-alias','delete-reinsert-alias','closure','self-assign','recursive-hash'])test('hash ownership at every OP: '+name,()=>{
 const c=cases.find(c=>c.name===name);let boundaries=0;
 // Exercise the portable machine in OP slices, checking every observable boundary.
 return import('../../build/m20/session.mjs').then(({ExecutionSession})=>{
 const session=new ExecutionSession({stage:'M20',symbols:abi,origin:image.origin,entry:image.entry},image.binary,c.source);
 do{session.start('op');while(session.status==='running')session.advance();const o=session.snapshot();if(o.phase>=2){ownershipInvariant(o,o.valueStack);boundaries++;}}while(session.status==='paused');
 assert.equal(session.snapshot().exitCode,0);assert.ok(boundaries>0);observations.push({name,kind:'hash OP ownership',boundaries});
 });
});
after(()=>save('hashes'));
for(const count of [10,100,1000])test('hash allocations plateau: '+count,()=>{
 const source=`my $n=0;while($n<${count}){my %h=(a=>1,b=>2);for(values %h){$_++;}delete $h{a};$h{c}=3;%h=(d=>4);$n++;}print $n;`;
 const {o}=execute('hash plateau '+count,source,{stdout:String(count),maxTstates:800000000});comparePerl('hash plateau '+count,source,String(count));
 assert.equal(o.pool.live,1);assert.equal(o.heap.used,0);assert.equal(o.loops.depth,0);
 observations.push({kind:'hash plateau',count,pool:o.pool.highWater,heap:o.heap.highWater,tstates:o.tstates});
});
test('hashes grow, delete collision-prefix keys and compare without enumeration order',()=>{
 const source=`my %h;my $n=0;while($n<40){$h{"key".$n}=$n+1;$n++;}my $sum=0;for(keys %h){$sum+=$h{$_};}print $sum,scalar %h;delete $h{key20};print exists $h{key20},$h{key21};`;
 execute('hash40',source,{stdout:'8204022',maxTstates:60000000});comparePerl('hash40',source,'8204022');
});
test('hash capacity errors preserve source and avoid writes to adjacent code',()=>{
 const source='my %h;my $n=0;while($n<600){$h{$n}=$n;$n++;}';
 const r=runSource(source,{image,maxTstates:900000000});assert.equal(r.fault,null);assert.equal(r.termination,'abnormal');assert.ok([abi.E_HEAP,abi.E_POOL].includes(r.exitCode));
 assert.deepEqual(Buffer.from(r.memory.slice(abi.SOURCE_BASE,abi.SOURCE_BASE+source.length)),Buffer.from(source));observations.push({kind:'hash capacity',exitCode:r.exitCode,stderr:r.stderr.toString(),tstates:r.state.tstates});
});
for(const source of ['my %h; each %h;','my %h; print @h{qw(a b)};','my %h; keys %h=3;'])test('deferred hash syntax is rejected: '+source,()=>{
 const r=runSource(source,{image});assert.equal(r.termination,'abnormal');assert.equal(r.traceCount,0);assert.equal(r.fault,null);
});

test('long flat hash initializer avoids nested marks',()=>{
 const entries=Array.from({length:40},(_,i)=>`'key${i}'=>${i+1}`).join(',');
 const r=runSource(`my %h=(${entries});print scalar keys %h;`,{image,maxTstates:30000000});assert.equal(r.fault,null);assert.equal(r.exitCode,0);assert.equal(r.stdout.toString(),"40");
 observations.push({kind:'hash initializer mark capacity',pairs:40,exitCode:r.exitCode,stderr:r.stderr.toString()});
});
