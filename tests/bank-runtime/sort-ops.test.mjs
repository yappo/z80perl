import test from 'node:test';
import assert from 'node:assert/strict';
import {program,run,constant,output,load,set,perl} from './fixture.mjs';
const op=(kind,flags=0)=>({kind,flags});
const b=(kind,binding=0,flags=0)=>({kind,binding,flags});
const mark=Object.freeze(op(53)),drop=Object.freeze(op(29)),statement=Object.freeze(op(24));
const stdout=f=>Buffer.from(f.machine.stdout).toString();
const edge=(row,offset,target,table='probe_ops+')=>`${load('probe_ops+'+row*4)}\nCALL op32_view\nJP C,failed\nLD DE,${offset}\nADD HL,DE\nEX DE,HL\nLD HL,${table+target*4}\nLD BC,4\nLDIR`;
// Prepared OPs exercise the production Z80 kernel and bank-call gate.
function sortProgram(values,{context=64,outerMark=context===64,input=values.map((_,i)=>constant(i)),prefix=[],body=null,capture=true,finish=null,bindingRows=[{name:'$a',flags:1},{name:'$b',flags:1}],...options}={}){
 const before=[...prefix,...(outerMark?[mark]:[]),mark,...input],enter=before.length,step=enter+1,bodyStart=step+1;
 const block=body===null?[]:[{kind:15,flags:16,operand:42},...body,...(capture?[op(94)]:[]),{kind:16,next:step}],end=bodyStart+block.length;
 const after=finish??(context===64?[op(2,16),drop,statement]:context===16?[drop,statement]:output);
 return program(values,[...before,b(92,0,2|context),{kind:93,next:end},...block,...after],{bindingRows,...options,beforeContext:edge(enter,24,1,'probe_bindings+')+'\n'+(body===null?'':edge(step,8,bodyStart)+'\n')+(options.beforeContext??'')});
}
for(const values of [[3,2,1],[1,10,2,-1],['b','aa','a',''],[null,'0',''],[],['x']])test(`default sort follows ASCII string order ${JSON.stringify(values)}`,()=>{
 const f=sortProgram(values);run(f);assert.equal(stdout(f),perl(`my @x=(${values.map(v=>v===null?'undef':JSON.stringify(v)).join(',')});print sort @x;`));
});
for(const reverse of [false,true])test(`sort comparator runs numeric OPs (reverse=${reverse})`,()=>{
 const f=sortProgram([3,1,2],{body:[b(3,reverse?1:0),b(3,reverse?0:1),op(40)]});run(f);assert.equal(stdout(f),perl(`print sort {${reverse?'$b <=> $a':'$a <=> $b'}} (3,1,2);`));
});
test('void sort evaluates inputs but never executes a comparison block',()=>{
 const f=sortProgram([3,2,1,'BAD'],{context:16,input:[constant(0),constant(1),constant(2)],body:[constant(3),{kind:26,operand:1}]});run(f);assert.equal(stdout(f),'');assert.equal(f.machine.stderr.length,0);
});
test('scalar sort is explicitly rejected and all input owners are released',()=>{const f=sortProgram([2,1],{context:0});run(f,27);});
test('equal comparisons preserve the input order',()=>{const f=sortProgram(['c','a','b',0],{input:[constant(0),constant(1),constant(2)],body:[constant(3)]});run(f);assert.equal(stdout(f),perl('print sort {0} ("c","a","b");'));});
test('an empty captured comparator result behaves as zero',()=>{const f=sortProgram(['c','a','b'],{body:[],capture:false});run(f);assert.equal(stdout(f),'cab');});
test('sort restores both global comparator bindings',()=>{
 const f=sortProgram([3,2,1,7,8],{prefix:[constant(3),b(6),statement,constant(4),b(6,1),statement],input:[constant(0),constant(1),constant(2)],body:[b(3),b(3,1),op(40)],finish:[op(2,16),drop,b(3),...output,b(3,1),...output]});run(f);assert.equal(stdout(f),perl('$a=7;$b=8;print sort {$a<=>$b} (3,2,1);print $a,$b;'));
});
test('wantarray in a comparator is undef',()=>{const f=sortProgram([3,2,1],{body:[op(64),op(39)]});run(f);assert.equal(stdout(f),perl('print sort {defined wantarray} (3,2,1);'));});
test('RETURN in a comparator ends the comparison instead of the enclosing program',()=>{
 const f=sortProgram([3,1,2],{body:[mark,b(3),b(3,1),op(40),op(31)],capture:false});run(f);assert.equal(stdout(f),perl('print sort {return $a<=>$b} (3,1,2);'));
});
for(const control of [0,1,2])test(`loop control ${control} cannot leave a comparator`,()=>{const f=sortProgram([2,1],{body:[op(68,control)],capture:false});run(f,25);});
test('a nonnumeric comparator result converts to zero and releases its localized bindings',()=>{const f=sortProgram([2,1,'x'],{input:[constant(0),constant(1)],body:[constant(2)]});run(f);assert.equal(stdout(f),perl('print sort {"x"} (2,1);'));});
for(const namespace of ['VC_NAMESPACE','V32_NAMESPACE'])for(const budget of [0,1,2,3,4,8,16,64])test(`sort cleans up with ${budget} available ${namespace} identities`,()=>{
 const f=sortProgram([2,1],{body:[b(3),b(3,1),op(40)],before:set(namespace+'+4',budget?0x100000000-budget:0)});run(f,budget===64||budget===16&&namespace==='VC_NAMESPACE'?0:7);if(budget===64||budget===16&&namespace==='VC_NAMESPACE')assert.equal(stdout(f),'12');
});

test('sort result aliases the original scalar and restores a mutable comparator binding',()=>{
 const f=sortProgram([4,9],{outerMark:false,prefix:[constant(0),b(5,2,1),statement],input:[b(3,2)],finish:[constant(1),op(57,1),drop,b(3,2),...output],bindingRows:[{name:'$a',flags:1},{name:'$b',flags:1},{name:'$x'}]});run(f);assert.equal(stdout(f),perl('my $x=4;for(sort($x)){$_=9}print $x;'));
});
test('a comparator cannot increment its readonly input',()=>{const f=sortProgram([2,1],{body:[b(13),b(3),b(3,1),op(40)]});run(f,10);});
test('sort follows 32-bit OP and SV identities',()=>{const f=sortProgram([2,1,3],{highIds:true,body:[b(3),b(3,1),op(40)]});run(f);assert.equal(stdout(f),'123');});
test('default sort compares PV ranges across the 65536-byte boundary',()=>{
 const values=[{length:65537,byte:97,tailByte:99},{length:65537,byte:97,tailByte:98}];
 const f=sortProgram(values,{pages:256,maxTstates:300_000_000});run(f);
 assert.equal(f.machine.stdout.length,131074);assert.equal(f.machine.stdout[65536],98);assert.equal(f.machine.stdout[131073],99);
});
test('an inherited list expression in the comparator uses scalar context',()=>{
 const f=sortProgram([2,1,-1,1],{input:[constant(0),constant(1)],body:[mark,constant(2),constant(3),op(54,32)]});run(f);assert.equal(stdout(f),perl('print sort {(-1,1)} (2,1);'));
});
test('DIE inside a comparator releases both saved globals and its input AV',()=>{
 const f=sortProgram([2,1,'stop\n',7,8],{prefix:[constant(3),b(6),statement,constant(4),b(6,1),statement],input:[constant(0),constant(1)],body:[constant(2),{kind:26,operand:1}],capture:false});run(f,35);assert.equal(Buffer.from(f.machine.stderr).toString(),'stop\n');
});

test('comparator RETURN unwinds a nested ordinary loop and its scopes',()=>{
 const body=[op(65,4),mark,b(3),b(3,1),op(40),op(31),op(67)];
 const f=sortProgram([2,1],{body,capture:false,beforeContext:edge(7,8,8)+'\n'+edge(7,16,8)+'\n'+edge(7,24,13)});run(f);assert.equal(stdout(f),perl('print sort {{return $a<=>$b}} (2,1);'));
});
test('comparator RETURN unwinds a nested map without returning from the enclosing program',()=>{
 const body=[mark,constant(2),b(92,2),{kind:93,next:18},{kind:15,flags:16,operand:43},mark,b(3),b(3,1),op(40),op(31),{kind:16,next:10},drop,constant(2)];
 const f=sortProgram([2,1,0],{input:[constant(0),constant(1)],body,bindingRows:[{name:'$a',flags:1},{name:'$b',flags:1},{name:'$_',flags:1}],beforeContext:edge(10,8,11)});run(f);assert.equal(stdout(f),perl('print sort {scalar map {return $a<=>$b} (0);0} (2,1);'));
});
test('an inner default sort restores the outer comparator aliases',()=>{
 // Outer body starts at row 7. The inner sort has no comparison block.
 const body=[mark,constant(2),constant(3),b(92,0,66),{kind:93,next:12},{kind:2,operand:2},drop,b(3),b(3,1),op(40)];
 const f=sortProgram([2,1,'y','x'],{input:[constant(0),constant(1)],body,beforeContext:edge(10,24,1,'probe_bindings+')});run(f);assert.equal(stdout(f),perl('print sort {print sort ("y","x");$a<=>$b} (2,1);'));
});
