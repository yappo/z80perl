import test from 'node:test';
import assert from 'node:assert/strict';
import {program,run,constant,output,load,set,perl} from './fixture.mjs';
const op=(kind,flags=0)=>({kind,flags});
const b=(kind,binding=0,flags=0)=>({kind,binding,flags});
const mark=Object.freeze(op(53)),drop=Object.freeze(op(29)),statement=Object.freeze(op(24)),print=[{kind:2,operand:1},drop];
const stdout=f=>Buffer.from(f.machine.stdout).toString();
const edge=(row,offset,target)=>`${load('probe_ops+'+row*4)}\nCALL op32_view\nJP C,failed\nLD DE,${offset}\nADD HL,DE\nEX DE,HL\nLD HL,probe_ops+${target*4}\nLD BC,4\nLDIR`;
// Prepared OPs only: source parsing remains the later B4 connection.
function listProgram(values,{mode=0,context=64,outerMark=context===64,input=values.map((_,i)=>constant(i)),prefix=[],body=[b(3)],capture=true,finish=null,bindingRows=[{name:'$_',flags:1}],...options}={}){
 const before=[...prefix,...(outerMark?[mark]:[]),mark,...input],enter=before.length,step=enter+1,bodyStart=step+1;
 const block=[{kind:15,flags:16,operand:42},...body,...(capture?[op(94)]:[]),{kind:16,next:step}],end=bodyStart+block.length;
 const after=finish??(context===64?[op(2,16),drop,statement]:context===16?[drop,statement]:output);
 return program(values,[...before,b(92,0,mode|context),{kind:93,next:end},...block,...after],{bindingRows,...options,beforeContext:edge(step,8,bodyStart)+'\n'+edge(step,12,end)+'\n'+(options.beforeContext??'')});
}
for(const mode of [0,1])for(const context of [0,16,64])test(`${mode?'grep':'map'} uses context ${context} and the private block floor`,()=>{
 const f=listProgram([1,2,3,2],{mode,context,input:[constant(0),constant(1),constant(2)],body:[b(3),constant(3),op(mode?21:9)]});run(f);
 const expr=mode?'grep {$_>2} (1,2,3)':'map {$_*2} (1,2,3)';assert.equal(stdout(f),perl(context===64?`print ${expr};`:context===16?`${expr};`:`print scalar(${expr});`));
});
for(const mode of [0,1])for(const context of [0,64])test(`empty ${mode?'grep':'map'} returns an empty list or zero count (${context})`,()=>{
 const f=listProgram([],{mode,context,input:[]});run(f);assert.equal(stdout(f),context===64?'':'0');
});
test('map captures every list result in order and takes mutable snapshots',()=>{
 const f=listProgram([1,2],{body:[b(3),b(3)],finish:[op(2,16),drop,statement]});run(f);assert.equal(stdout(f),perl('print map {($_,$_)} (1,2);'));
});
for(const mode of [0,1])test(`${mode?'grep':'map'} restores an existing global topic after writing its aliased input`,()=>{
 const f=listProgram([9,4],{mode,prefix:[constant(0),b(6),statement,constant(1),b(5,1,1),statement],input:[b(3,1)],body:[b(13),b(3)],finish:[op(2,16),drop,b(3),...print,b(3,1),...output],bindingRows:[{name:'$_',flags:1},{name:'$a'}]});run(f);
 assert.equal(stdout(f),perl(`$_=9;my $a=4;print ${mode?'grep':'map'} {++$_;$_} ($a);print $_,$a;`));
});
for(const mode of [0,1])test(`${mode?'grep retains an alias':'map returns a copy'} to its input scalar`,()=>{
 const f=listProgram([4,9],{mode,context:64,outerMark:false,prefix:[constant(0),b(5,1,1),statement],input:[b(3,1)],body:[b(3)],finish:[constant(1),op(57,1),drop,b(3,1),...output],bindingRows:[{name:'$_',flags:1},{name:'$a'}]});run(f);
 assert.equal(stdout(f),perl(`my $a=4;for(${mode?'grep':'map'} {$_} ($a)){$_=9}print $a;`));
});
test('a WARN tail contributes true for each map iteration',()=>{
 const f=listProgram([1,2,'w\n'],{input:[constant(0),constant(1)],body:[constant(2),{kind:25,flags:32,operand:1}],capture:false});run(f);
 assert.equal(stdout(f),'11');assert.equal(Buffer.from(f.machine.stderr).toString(),'w\nw\n');
});
test('an empty block capture yields no map elements',()=>{
 const f=listProgram([1,2],{body:[],capture:false});run(f);assert.equal(stdout(f),perl('print map {;} (1,2);'));
});
for(const rows of [[op(94)],[{kind:15,operand:42,flags:16}],[op(93)]])test('list block instructions outside their context fail without leaking owners',()=>{
 const f=program([],rows);run(f,rows[0].kind===93?26:13);
});
for(const namespace of ['VC_NAMESPACE','V32_NAMESPACE'])for(const budget of [0,1,2,3,4])test(`map releases partial owners with ${budget} available ${namespace} identities`,()=>{
 const f=listProgram([1],{before:set(namespace+'+4',budget?0x100000000-budget:0)});run(f,7);
});

test('nested maps restore the outer topic and capture all inner results',()=>{
 const body=[mark,constant(2),constant(3),b(92,0,64),{kind:93,next:18},{kind:15,flags:16,operand:43},b(3),constant(4),op(9),op(94),{kind:16,next:11},b(3)];
 const f=listProgram([1,2,3,4,2],{input:[constant(0),constant(1)],body,beforeContext:edge(11,8,12)});run(f);assert.equal(stdout(f),perl('print map {(map {$_*2} (3,4)), $_} (1,2);'));
});
for(const mode of [0,1])test(`a tail condition contributes its false result to ${mode?'grep':'map'}`,()=>{
 // No selected then block: COND_EXPR keeps the tested value as the result.
 const body=[b(3),{kind:23,flags:16,jump:12},{kind:15,flags:16,operand:43},constant(1),op(94),op(16)];
 const f=listProgram([0,9],{mode,input:[constant(0)],body,capture:false});run(f);assert.equal(stdout(f),perl(`print ${mode?'grep':'map'} {if($_){9}} (0);`));
});
