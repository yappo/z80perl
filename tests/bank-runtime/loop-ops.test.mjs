import test from 'node:test';
import assert from 'node:assert/strict';
import {program,run,constant,output,load,set,perl} from './fixture.mjs';
import {record,buffer,u32,storedId} from '../bank-b4/inspect.mjs';
const op=(kind,flags=0)=>({kind,flags});
const b=(kind,binding=0,flags=0)=>({kind,binding,flags});
const stdout=f=>Buffer.from(f.machine.stdout).toString();
const mark=op(53),statement=op(24),drop=op(29),print=[{kind:2,operand:1},drop];
const edges=rows=>rows.map(([row,offset,target])=>`${load('probe_ops+'+row*4)}\nCALL op32_view\nJP C,failed\nLD DE,${offset}\nADD HL,DE\nEX DE,HL\nLD HL,probe_ops+${target*4}\nLD BC,4\nLDIR`).join('\n');
const live=f=>{f.machine.advance(100_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);assert.equal(f.machine.done,false,f.machine.fault);};
function foreachProgram({input=[constant(1),constant(2)],body=[b(3),...print,statement],extra=[],values=[9,1,2],bindingRows=[{name:'$i'}],flags=1,...settings}={}){
 const prefix=[constant(0),b(bindingRows[0].flags&1?6:5,0,bindingRows[0].flags&1?0:1),statement,...extra,mark,...input],enter=prefix.length,iter=enter+1,start=iter+1,exit=start+body.length;
 body=body.map(r=>({...r}));body.at(-1).next=iter;
 return program(values,[...prefix,b(65,0,flags),{kind:66,next:exit},...body,op(67),b(3),...output],{bindingRows,...settings,beforeContext:edges([[enter,24,iter],[iter,8,start]])+'\n'+(settings.beforeContext??'')});
}
for(const global of [false,true])for(const highIds of [false,true])test(`foreach visits its list and restores the iterator (global=${global}, high=${highIds})`,()=>{
 const f=foreachProgram({highIds,bindingRows:[{name:'$i',flags:global?1:0}]});
 run(f);assert.equal(stdout(f),perl(`${global?'':'my '}$i=9;for $i(1,2){print $i}print $i;`));
});
test('foreach over an empty list restores the previous iterator without running its body',()=>{
 const f=foreachProgram({input:[]});run(f);assert.equal(stdout(f),'9');
});
test('foreach writes through its list aliases and restores the old scalar',()=>{
 const f=foreachProgram({input:[b(3,1),b(3,2)],body:[b(13),b(3),...print,statement],extra:[constant(1),b(5,1,1),statement,constant(2),b(5,2,1),statement],bindingRows:[{name:'$i'},{name:'$a'},{name:'$b'}]});
 run(f);assert.equal(stdout(f),perl('my $i=9;my $a=1;my $b=2;for $i($a,$b){++$i;print $i}print $i;'));
});
test('foreach refuses modification of a readonly literal and still releases its loop owners',()=>{
 const f=foreachProgram({body:[b(13),statement]});run(f,10);assert.equal(stdout(f),'');
});
test('foreach restores an undeclared global after temporarily aliasing its input',()=>{
 const rows=[mark,constant(0),constant(1),b(65,0,1),{kind:66,next:9},b(3),...print,{kind:24,next:4},op(67),b(3),...output];
 const f=program([1,2],rows,{bindingRows:[{name:'$i',flags:1}],beforeContext:edges([[3,24,4],[4,8,5]])});run(f);assert.equal(stdout(f),perl('for $i(1,2){print $i}print $i;'));
});
test('while follows its condition/body/back edge and releases each lexical scope',()=>{
 const rows=[constant(0),b(5,0,1),statement,{kind:65,jump:4},b(3),constant(1),op(19),{kind:23,jump:15},{kind:15,operand:1},b(3),...print,b(13),op(16),{kind:24,next:4},op(67),b(3),...output];
 const f=program([0,3],rows,{bindingRows:[{name:'$n'}],beforeContext:edges([[3,8,7],[3,12,16],[3,24,15]])});run(f);assert.equal(stdout(f),perl('my $n=0;while($n<3){print $n;++$n}print $n;'));
});
for(const control of [0,1,2])test(`loop control ${control} exits scopes and selects the proper next edge`,()=>{
 // The first body increments n, then transfers. On reaching n==2 the branch
 // skips the control, avoiding an unbounded redo while distinguishing next.
 const rows=[constant(0),b(5,0,1),statement,{kind:65,jump:4},b(3),constant(1),op(19),{kind:23,jump:20},{kind:15,operand:1},b(13),b(3),...print,b(3),constant(2),op(19),{kind:23,jump:18},op(68,control),op(16),{kind:24,next:4},op(67),b(3),...output];
 const f=program([0,3,2],rows,{bindingRows:[{name:'$n'}],beforeContext:edges([[3,8,7],[3,24,20]])});run(f);assert.equal(stdout(f),perl(`my $n=0;while($n<3){++$n;print $n;${['last','next','redo'][control]} if $n<2}print $n;`));
});
for(const control of [0,1,2])test(`loop control ${control} outside a loop has a checked language status`,()=>{
 const f=program([],[op(68,control)]);run(f,25);
});
test('an incomplete loop remains inspectable and is reclaimed on context deletion',()=>{
 const f=program([],[{kind:65,flags:4}],{beforeContext:edges([[0,8,0],[0,24,0],[0,16,0]])});live(f);assert.equal(f.memory.read(0xE820),26);
 const c=record(f,'X32_NAMESPACE',storedId(f,0xE804)),state=f.memory.peekPhysical(c[0]|c[1]<<8,0,4096);assert.equal(u32(record(f,'VC_NAMESPACE',u32(state,0x2a8)),0),1);run(f,26);
});

test('invalid loop-control flags return through the normal error path',()=>{
 const f=program([],[op(68,3)]);run(f,13);
});
for(const depth of [3,80])test(`loop frame storage grows across pages at depth ${depth} without growing the CPU stack`,()=>{
 const rows=[...Array.from({length:depth},()=>op(65,4)),...Array.from({length:depth},()=>op(67)),statement];
 const f=program([],rows,{highIds:true,maxTstates:150_000_000,beforeContext:`LD IX,probe_ops\nLD B,${depth}\ndeep_edges:\nPUSH BC\nLD L,(IX+0)\nLD H,(IX+1)\nLD E,(IX+2)\nLD D,(IX+3)\nCALL op32_view\nJP C,failed\nLD DE,4\nADD HL,DE\nPUSH HL\nLD DE,4\nADD HL,DE\nEX DE,HL\nPOP HL\nLD BC,4\nLDIR\nLD DE,4\nADD IX,DE\nPOP BC\nDJNZ deep_edges`});
 const at=label=>m=>{const c=m.cpu.getState();return !c.queueDepth&&c.registers.pc===f.symbols[label]};
 f.machine.advance(150_000_000,at('RUN_START'));assert.equal(f.machine.done,false);
 f.machine.minSp=0xfffe; // Measure loop execution, independently of IO boot/close.
 f.machine.advance(150_000_000,at('LIVE'));assert.equal(f.machine.done,false);
 const cpuStackBytes=0xfffe-f.machine.minSp;run(f);
 assert.ok(cpuStackBytes<=100);console.log(JSON.stringify({loopDepth:depth,cpuStackBytes,tstates:f.machine.cpu.getState().tstates}));
});
for(const namespace of ['VC_NAMESPACE','V32_NAMESPACE'])for(const budget of namespace==='VC_NAMESPACE'?[0,1]:[0,1,2,3,16])test(`foreach preserves and releases owners with ${budget} available ${namespace} identities`,()=>{
 const f=foreachProgram({before:set(namespace+'+4',budget?0x100000000-budget:0)});
 // Current print also creates its IO result. Keep exhausted budgets and
 // a successful budget, checking recovery after both outcomes.
 const succeeds=namespace==='V32_NAMESPACE'&&budget===16;run(f,succeeds?0:7);
 if(succeeds)assert.equal(stdout(f),'129');
});

for(const hash of [false,true])test(`foreach evaluates a ${hash?'hash':'array'} element as an lvalue and writes its scalar`,()=>{
 const element=hash?70:51,count=hash?69:50,container=hash?71:55;
 const f=foreachProgram({values:[9,hash?'x':2,4],extra:[b(container,1,4),drop],input:[constant(1),b(element,1,1)],body:[b(count,1),...print,constant(2),b(6),b(13),b(3),...print,statement],bindingRows:[{name:'$i'},{name:hash?'%a':'@a',flags:hash?4:2}]});run(f);
 assert.equal(stdout(f),perl(hash?'my $i=9;my %a;for $i($a{x}){print scalar(%a);$i=4;++$i;print $i}print $i;':'my $i=9;my @a;for $i($a[2]){print scalar(@a);$i=4;++$i;print $i}print $i;'));
});
test('foreach keeps a selected element alive after pop removes it from its original array',()=>{
 const f=foreachProgram({values:[9,0,4],extra:[b(55,1,4),drop],input:[constant(1),b(51,1,1)],body:[b(55,1),op(61),drop,constant(2),b(6),b(3),...print,b(50,1),...print,statement],bindingRows:[{name:'$i'},{name:'@a',flags:2}]});run(f);
 assert.equal(stdout(f),perl('my $i=9;my @a;for $i($a[0]){pop @a;$i=4;print $i,scalar(@a)}print $i;'));
});
test('foreach retains a substr update target across repeated assignment',()=>{
 const f=foreachProgram({values:[9,'1234',1,2,5],extra:[constant(1),b(5,1,1),statement],input:[b(3,1),constant(2),constant(3),{kind:90,flags:1,operand:3}],body:[constant(4),b(6),b(3,1),...print,b(3),...print,constant(3),b(6),b(3,1),...print,statement],bindingRows:[{name:'$i'},{name:'$s'}]});run(f);
 assert.equal(stdout(f),perl('my $i=9;my $s="1234";for $i(substr($s,1,2)){$i=5;print $s,$i;$i=2;print $s}print $i;'));
});
test('a modifier loop is skipped when last searches for the enclosing block loop',()=>{
 const rows=[op(65,4),op(65,6),op(68),op(67),op(67),constant(0),...output];
 const f=program(['ok'],rows,{beforeContext:edges([[0,8,1],[0,16,1],[0,24,4],[1,8,2],[1,16,2],[1,24,3]])});run(f);assert.equal(stdout(f),'ok');
});

for(const increment of [false,true])test(`foreach over an array hole delays creation until ${increment?'increment':'assignment'}`,()=>{
 const extra=[b(55,1,4),drop,constant(2),constant(1),b(51,1,1),op(57),drop,statement];
 const body=[...(increment?[b(13)]:[constant(3),b(6)]),b(3),...print,statement];
 const f=foreachProgram({values:[9,1,9,4],extra,input:[b(50,1,66)],body,bindingRows:[{name:'$i'},{name:'@a',flags:2}]});
 f.machine.advance(100_000_000,m=>!m.cpu.getState().queueDepth&&m.trace.at(-1)?.id===storedId(f,f.symbols.PROBE_OPS+15*4));assert.equal(f.machine.done,false,f.machine.fault);
 const c=record(f,'X32_NAMESPACE',storedId(f,0xE804)),s=f.memory.peekPhysical(c[0]|c[1]<<8,0,4096),pad=record(f,'V32_NAMESPACE',u32(s,0x80)),pv=record(f,'VC_NAMESPACE',u32(pad,8)),entries=buffer(f,u32(pv,8));
 const array=record(f,'V32_NAMESPACE',u32(entries,12)),av=record(f,'VC_NAMESPACE',u32(array,8));
 assert.equal(u32(buffer(f,u32(av,8))),0,'entering the iterator leaves the original hole empty');
 run(f);assert.equal(stdout(f),perl(`my $i=9;my @a;$a[1]=9;for $i(@a){${increment?'++$i':'$i=4'};print $i}print $i;`));
});
