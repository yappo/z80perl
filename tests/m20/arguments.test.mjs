import test,{after} from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {ExecutionSession} from '../../build/m20/session.mjs';
import {execute,comparePerl,save,observations,image,abi,ownershipInvariant} from './helpers.mjs';
const cases=JSON.parse(fs.readFileSync('tests/m20/argument-reference-cases.json'));
for(const c of cases.filter(c=>c.name!=='missing-removed-existing'))test('arguments and context: '+c.name,()=>{
 let code=0,stderr=c.stderr;
 if(c.status){code=c.name==='my-arg-array'?abi.E_UNSUPPORTED:c.name==='missing-negative'?abi.E_ARRAY_INDEX:abi.E_READONLY;
 if(code===abi.E_UNSUPPORTED)stderr='Z80 unsupported syntax at case.pl line 1.\n';
 if(code===abi.E_ARRAY_INDEX)stderr='Z80 array index out of range at case.pl line 1.\n';}
 const {o}=execute(c.name,c.source,{stdout:c.stdout,code,stderr,compileError:c.name==='my-arg-array'});
 comparePerl(c.name,c.source,c.stdout,{abnormal:!!c.status,stderr:c.stderr});
 if(!code){assert.equal(o.marks.depth,0);assert.equal(o.argumentsId,c.name==='global-arguments'?o.argumentsId:0);}
});
// The fixed reference panics on this exact input; do not specify its allocator
// address or reproduce its use-after-free. The counted stack retains the SV.
test('an aliased element survives removal from its original array',()=>{
 const c=cases.find(c=>c.name==='missing-removed-existing');
 execute(c.name,c.source,{stdout:'0'});
});
const metadata={stage:'M20',symbols:abi,origin:image.origin,entry:image.entry,perl:'5.44.0',binarySha256:'test-image'};
const finish=s=>{while(s.status==='running')s.advance();return s.snapshot();};
for(const [name,source] of [
 ['deferred owner','sub inner{$_[0]++;}sub outer{inner($_[0]);print $_[0];}my @a;outer($a[3]);print @a;'],
 ['nested list return','sub f{my $n=shift;if($n){return ($n,f($n-1));}return ();}my @a=f(3);print @a;'],
 ['closure arguments','sub make{my ($n)=@_;sub{my $step=shift;$n+=$step;return ($n,$step);}}my $f=make(3);print $f->(2);$f=undef;'],
 ['reassigned arguments','sub f{my($n)=@_;@_=($n+1,3);print @_;}my $n=7;f($n);print $n;'],
 ])test('argument owners at every OP: '+name,()=>{
 const s=new ExecutionSession(metadata,image.binary,source);s.start('compile');finish(s);
 let steps=0,aliasSeen=false,listSeen=false;const frames=[];
 while(!s.machine.done){s.start('op');const o=finish(s);assert.notEqual(o.status,'timeout');ownershipInvariant(o,o.valueStack);steps++;
 aliasSeen ||= o.aliases.length>0;listSeen ||= o.calls.frames.some(f=>f.context==='list');
 if(o.calls.depth)frames.push({op:o.currentOp,argumentsId:o.argumentsId,calls:o.calls,aliases:o.aliases,marks:o.marks});}
 assert.equal(s.snapshot().status,'normal');if(name==='deferred owner')assert.ok(aliasSeen);if(name==='nested list return')assert.ok(listSeen);
 observations.push({name,source,steps,aliasSeen,listSeen,frames});
 });
let plateau;
for(const n of [10,100,1000])test('argument and return lifetimes plateau: '+n,()=>{
 const source=`sub f{$_[0]++;return ($_[0], 'a'.'b');}my $i=0;my $n=0;while($i<${n}){my @a=f($n);$i++;}print $n;`;
 const {o}=execute('argument-plateau-'+n,source,{stdout:String(n),maxTstates:300_000_000,traceLimit:0});
 const resources={pool:o.pool.live,peak:o.pool.highWater,heap:o.heap.used,heapPeak:o.heap.highWater,marks:o.marks.highWater};
 if(plateau)assert.deepEqual(resources,plateau);else plateau=resources;
 comparePerl('argument-plateau-'+n,source,String(n));observations.push({name:'argument-plateau',iterations:n,resources,tstates:o.tstates});
});
test('readonly failure leaves the constant SV unchanged',()=>{
 const s=new ExecutionSession(metadata,image.binary,'sub f{$_[0]=9;}f(3);');s.start('compile');finish(s);
 const before=s.machine.memory.slice(abi.SV_BASE,abi.SV_END);s.start();const o=finish(s);
 assert.equal(o.exitCode,abi.E_READONLY);assert.deepEqual(s.machine.memory.slice(abi.SV_BASE,abi.SV_END),before);
});
after(()=>save('arguments'));
