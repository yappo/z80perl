import test from 'node:test';
import assert from 'node:assert/strict';
import {record,buffer,u32,storedId} from '../bank-b4/inspect.mjs';
import {program,run,constant,output,perl,load,save,set,value,literals,bindings,ops} from './fixture.mjs';
const op=(kind,flags=0)=>({kind,flags});
const b=(kind,binding=0,flags=0)=>({kind,binding,flags});
const mark=Object.freeze(op(53)),drop=Object.freeze(op(29)),ret=Object.freeze(op(31)),leave=Object.freeze(op(32)),statement=Object.freeze(op(24));
const print=[{kind:2,operand:1},drop];
const stdout=f=>Buffer.from(f.machine.stdout).toString();
// Factory setup executes entirely on the Z80. It supplies prepared OPs and
// function metadata, not a host compiler or a Perl-source execution path.
function install(entry,{binding=0,captures=[],global=false,constantFunction=false,nestedSetup=''}={}) {
  return `${load('0xE804')}\nCALL exec32_view\n${set('FN32_NAME',0)}\n${set('FN32_PARENT',0)}\nLD A,1\nLD (FN32_FLAGS),A
${load('0xE800')}\nCALL function32_new\nJP C,failed\n${save('probe_work+0')}
${nestedSetup}
${load('probe_ops+'+entry*4)}\n${save('FN32_ENTRY')}\n${save('FN32_ROOT')}\n${set('FN32_LOCATION',0)}
${load('probe_work+0')}\nCALL function32_define\nJP C,failed\n${constantFunction?`${load('probe_work+0')}\nCALL function32_view\nLD DE,24\nADD HL,DE\nSET 2,(HL)`:''}\n${load('probe_work+0')}\nCALL cv32_from_function\nJP C,failed\n${save('probe_work+4')}
${captures.map(i=>`${load('probe_bindings+'+i*4)}\n${save('C32_BINDING')}\nLD HL,(X32_PAD_ID)\nLD DE,(X32_PAD_ID+2)\nCALL pad32_ensure\nJP C,failed\n${save('C32_VALUE')}\n${load('probe_work+4')}\nCALL cv32_capture_add\nJP C,failed`).join('\n')}
${load('probe_work+4')}\nCALL sv32_make_rv\nJP C,failed\n${save('probe_work+8')}
${global?`${save('H32_VALUE')}\n${load('probe_bindings+'+binding*4)}\nCALL binding32_read\nJP C,failed\nLD HL,B32_CACHE\nLD DE,H32_KEY\nLD BC,4\nLDIR\nLD HL,(X32_GLOBAL_ID)\nLD DE,(X32_GLOBAL_ID+2)\nCALL hv32_set`:`${save('C32_VALUE')}\n${load('probe_bindings+'+binding*4)}\n${save('C32_BINDING')}\nLD HL,(X32_PAD_ID)\nLD DE,(X32_PAD_ID+2)\nCALL pad32_set`}
JP C,failed\n${load('probe_work+4')}\nCALL sv32_release\nJP C,failed\n${load('probe_work+8')}\nCALL sv32_release\nJP C,failed\nLD HL,12\nCALL exec32_map`;
}
function callProgram(values,main,body,settings={}) {
  const {bindingRows=[{name:'$c'},{name:'@_',flags:10}],before='',...other}=settings;
  main=main.map(r=>({...r}));main[main.length-1]={...main.at(-1),next:null};
  return program(values,[...main,...body],{bindingRows,before:install(main.length,settings)+'\n'+before,...other});
}
const live=f=>{f.machine.advance(300_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);assert.equal(f.machine.done,false,f.machine.fault);};

for(const highIds of [false,true])test(`CALLREF returns a scalar through a managed frame (high=${highIds})`,()=>{
 const f=callProgram([43],[b(3),mark,op(34),...print,statement],[mark,constant(0),ret],{highIds,beforeContext:highIds?set('FN32_NAMESPACE+4',0x80010000):''});
 run(f);assert.equal(stdout(f),perl('my $c=sub{return 43};print $c->();'));
});

test('return outside a sub is rejected without consuming an unrelated mark',()=>{
 const f=program([],[mark,ret]);run(f,20);
});

for(const [value,error] of [[null,21],[4,24],['x',24]])test(`CALLREF reports an undefined symbolic function for ${value} before entering a frame`,()=>{
 const f=program([value],[constant(0),mark,op(34),drop,statement]);run(f,error);
});

for(const flags of [0,1,3])test(`wantarray and return honor call context ${flags}`,()=>{
 const main=flags===3?[mark,b(3),mark,op(34,flags),op(2,16),drop,statement]:[b(3),mark,op(34,flags),...print,statement];
 const f=callProgram([],main,[mark,op(64),ret]);run(f);
 assert.equal(stdout(f),perl(flags===3?'my $c=sub{return wantarray};print $c->();':flags===0?'my $c=sub{return wantarray};print scalar $c->();':'my $c=sub{return wantarray};$c->();'));
});

test('list return snapshots all elements before releasing the private pad and arguments',()=>{
 const f=callProgram([4,7],[mark,b(3),mark,op(34,3),op(2,16),drop,statement],[mark,constant(0),constant(1),ret]);run(f);assert.equal(stdout(f),perl('my $c=sub{return(4,7)};print $c->();'));
});

test('an empty scalar return pushes undef and an empty list return adds no elements',()=>{
 const f=callProgram([], [b(3),mark,op(34),op(39),...print,mark,b(3),mark,op(34,3),op(2,16),drop,statement], [mark,ret]);run(f);assert.equal(stdout(f),'');
});

test('existing scalar arguments are aliases and a returned scalar is a value snapshot',()=>{
 const f=callProgram([3,9,0],[constant(0),b(5,2,1),b(3),mark,b(56,2),op(34),...print,b(3,2),...print,statement],
 [constant(1),constant(2),b(51,1,1),op(57),drop,mark,constant(2),b(51,1),ret],{bindingRows:[{name:'$c'},{name:'@_',flags:10},{name:'$x'}]});run(f);assert.equal(stdout(f),perl('my $x=3;my $c=sub{$_[0]=9;return $_[0]};print scalar $c->($x);print $x;'));
});

test('literal argument owners remain readonly and a failed call can be destroyed',()=>{
 const f=callProgram([3,9,0],[b(3),mark,constant(0),op(34),drop,statement], [constant(1),constant(2),b(51,1,1),op(57),drop,mark,ret]);run(f,10);
});

test('executing CV ownership survives assigning away the caller code reference',()=>{
 const f=callProgram([null,43],[b(3),mark,op(34),...print,b(3),op(39),...print,statement],
 [constant(0),b(6),mark,constant(1),ret],{bindingRows:[{name:'$c',flags:1}],global:true});run(f);assert.equal(stdout(f),perl('our $c;$c=sub{$c=undef;return 43};print scalar $c->();print defined $c;'));
});

export {install,callProgram};

test('nested calls restore the caller argument AV and dynamic wantarray context',()=>{
 const main=[b(3),mark,constant(0),op(34),...print,statement];
 // Recursion terminates on argument 0. Return the outer argument after the
 // recursive result was discarded, proving restoration of @_ on return.
 const entry=main.length;
 const recursive=[constant(2),b(51,1),{kind:48,jump:entry+14},b(3),mark,constant(1),op(34,2),drop,mark,constant(2),b(51,1),ret,op(49),op(49),mark,op(64),ret];
 const f=callProgram([7,0,0],main,recursive,{bindingRows:[{name:'$c',flags:1},{name:'@_',flags:10}],global:true});run(f);assert.equal(stdout(f),perl('our $c;$c=sub{if($_[0]){$c->(0);return $_[0]}return wantarray};print scalar $c->(7);'));
});

for(const depth of [3,40])test(`Perl recursion depth ${depth} uses managed frames and bounded CPU stack`,t=>{
 const main=[b(3),mark,constant(0),op(34),...print,statement],entry=main.length;
 const body=[constant(1),b(51,1),{kind:48,jump:entry+13},mark,b(3),mark,constant(1),b(51,1),constant(2),op(8),op(34,2),ret,leave,mark,constant(2),ret];
 const f=callProgram([depth,0,1],main,body,{bindingRows:[{name:'$c',flags:1},{name:'@_',flags:10}],global:true,maxTstates:600_000_000});
 run(f);assert.equal(stdout(f),'1');assert.ok(f.machine.minSp>=0xff00,`SP=${f.machine.minSp.toString(16)}`);t.diagnostic(JSON.stringify({depth,cpuStackBytes:0xfffe-f.machine.minSp,tstates:f.machine.cpu.getState().tstates}));
});

test('return unwinds scopes and pending marks belonging to the callee only',()=>{
 const main=[{kind:15,operand:1},mark,b(3),mark,op(34,3),op(2,16),drop,{kind:16,operand:1},statement];
 const f=callProgram([43],main,[{kind:15,operand:2},mark,mark,constant(0),ret]);run(f);assert.equal(stdout(f),'43');
});

test('a captured scalar remains shared between calls while each activation owns a fresh pad',()=>{
 const main=[b(3),mark,op(34),...print,b(3),mark,op(34),...print,statement];
 const f=callProgram([],main,[b(13,2),mark,b(3,2),ret],{bindingRows:[{name:'$c'},{name:'@_',flags:10},{name:'$n'}],captures:[2]});run(f);assert.equal(stdout(f),perl('my $n;my $c=sub{$n++;return $n};print scalar $c->();print scalar $c->();'));
});

test('an error in a nested call releases suspended pads, argument aliases and active CVs',()=>{
 const main=[b(3),mark,constant(0),op(34),drop,statement],entry=main.length;
 const body=[constant(1),b(51,1),{kind:48,jump:entry+12},mark,b(3),mark,constant(1),op(34),ret,leave,leave,leave,constant(0),constant(1),op(10),leave];
 const f=callProgram([1,0],main,body,{bindingRows:[{name:'$c',flags:1},{name:'@_',flags:10}],global:true});run(f,14);
});

test('substr argument writeback crosses a call frame and updates its original scalar',()=>{
 const f=callProgram(['abc',1,'X',0],[constant(0),b(5,2,1),b(3),mark,b(56,2),constant(1),constant(1),{kind:90,flags:1,operand:3},op(34),drop,b(3,2),...print,statement],
 [constant(2),constant(3),b(51,1,1),op(57),drop,mark,ret],{bindingRows:[{name:'$c'},{name:'@_',flags:10},{name:'$s'}]});run(f);assert.equal(stdout(f),perl('my $s="abc";my $c=sub{$_[0]="X"};$c->(substr($s,1,1));print $s;'));
});

test('passing and reading an absent array element does not allocate it',()=>{
 const main=[b(55,2,4),drop,b(3),mark,constant(0),b(51,2,2),op(34),drop,b(50,2),...print,statement];
 const f=callProgram([2,0],main,[constant(1),b(51,1),op(39),drop,mark,ret],{bindingRows:[{name:'$c'},{name:'@_',flags:10},{name:'@a',flags:2}]});run(f);assert.equal(stdout(f),'0');
});

for(const flags of [0,1,3])test(`an unmarked last expression supplies an implicit result in context ${flags}`,()=>{
 const main=flags===3?[mark,b(3),mark,op(34,flags),op(2,16),drop,statement]:[b(3),mark,op(34,flags),...print,statement];
 const f=callProgram([43],main,[constant(0),drop,leave]);run(f);assert.equal(stdout(f),flags===1?'':'43');
});
for(const flags of [0,1,3])test(`a marked last expression supplies its implicit result in context ${flags}`,()=>{
 const main=flags===3?[mark,b(3),mark,op(34,flags),op(2,16),drop,statement]:[b(3),mark,op(34,flags),...print,statement];
 const f=callProgram([4,7],main,[mark,constant(0),constant(1),op(29,16),leave]);run(f);assert.equal(stdout(f),flags===1?'':flags===0?'7':'47');
});

test('an implicit last assignment snapshots a local value before the private pad is released',()=>{
 const f=callProgram([43],[b(3),mark,op(34),...print,statement],[constant(0),b(5,2,1),leave],{bindingRows:[{name:'$c'},{name:'@_',flags:10},{name:'$x'}]});run(f);assert.equal(stdout(f),perl('my $c=sub{my $x=43};print scalar $c->();'));
});
for(const flags of [0,2])for(const kind of [13,14])test(`implicit ${kind===13?'increment':'decrement'} returns ${flags?'old':'new'} value`,()=>{
 const f=callProgram([43],[b(3),mark,op(34),...print,statement],[constant(0),b(5,2,1),b(kind,2,flags),leave],{bindingRows:[{name:'$c'},{name:'@_',flags:10},{name:'$x'}]});run(f);assert.equal(stdout(f),perl(`my $c=sub{my $x=43;${flags?'$x'+(kind===13?'++':'--'):(kind===13?'++':'--')+'$x'}};print scalar $c->();`));
});

test('an empty nested block replaces a previous last result with undef',()=>{
 const f=callProgram([43],[b(3),mark,op(34),op(39),...print,statement],[constant(0),drop,{kind:15,operand:1},{kind:16,operand:1},leave]);run(f);assert.equal(stdout(f),perl('my $c=sub{43;{;}};print defined scalar $c->();'));
});
for(const flags of [0,8])test(`a final false if/unless condition supplies its value (invert=${flags})`,()=>{
 const main=[b(3),mark,op(34),...print,statement],entry=main.length;
 const f=callProgram([flags?1:0],main,[constant(0),{kind:23,flags,jump:entry+2},leave]);run(f);assert.equal(stdout(f),String(flags?1:0));
});
for(const flags of [0,1])test(`a trailing while without a defined result diagnoses only a requested result (context=${flags})`,()=>{
 const main=[b(3),mark,op(34,flags),drop,statement],entry=main.length;
 const f=callProgram([0],main,[constant(0),{kind:23,flags:4,jump:entry+2},leave]);run(f,flags===0?23:0);
});

test('a later expression replaces an unspecified trailing-loop result',()=>{
 const main=[b(3),mark,op(34),...print,statement],entry=main.length;
 const f=callProgram([0,43],main,[constant(0),{kind:23,flags:4,jump:entry+2},constant(1),drop,leave]);run(f);assert.equal(stdout(f),'43');
});

test('argument packing copies a folded temporary while preserving the compiled constant',()=>{
 const before=`${load('probe_literals')}\nCALL sv32_view\nINC HL\nSET 6,(HL)`;
 const f=callProgram([3,9,0],[b(3),mark,constant(0),op(34),...print,constant(0),...print,statement], [constant(1),constant(2),b(51,1,1),op(57),drop,mark,constant(2),b(51,1),ret],{before});run(f);assert.equal(stdout(f),perl('my $c=sub{$_[0]=9;return $_[0]};print scalar $c->(1+2);print 1+2;'));
});

for(const constantFunction of [false,true])test(`return ownership preserves constant-CV readonly distinction (constant=${constantFunction})`,()=>{
 const f=callProgram([43,9],[b(3),mark,op(34),constant(1),op(57,1),...print,statement],[constant(0),drop,leave],{constantFunction});run(f,constantFunction?10:0);assert.equal(stdout(f),constantFunction?'':'9');
});

for(const namespace of ['VC_NAMESPACE','V32_NAMESPACE'])test(`call-entry allocation failure in ${namespace} leaves all ownership recoverable`,()=>{
 const f=callProgram([43],[b(3),mark,op(34),...print,statement],[mark,constant(0),ret],{before:set(namespace+'+4',0)});run(f,7);
});

test('top-level argument writes materialize an AV and survive a nested call',()=>{
 const f=callProgram([9,0,43],[constant(0),constant(1),b(51,1,1),op(57),drop,b(3),mark,constant(2),op(34),...print,constant(1),b(51,1),...print,statement], [mark,constant(1),b(51,1),ret]);run(f);assert.equal(stdout(f),perl('$_[0]=9;my $c=sub{return $_[0]};print scalar $c->(43);print $_[0];'));
});

test('a callee without a return edge cannot silently terminate the whole execution',()=>{
 const f=callProgram([], [b(3),mark,op(34),drop,statement],[statement]);run(f,13);
});

test('list arguments from an absent hash value retain a writeback alias',()=>{
 const f=callProgram(['x',9,0],[b(71,2,4),drop,b(3),mark,constant(0),b(70,2,2),op(34),drop,constant(0),b(70,2),...print,statement], [constant(1),constant(2),b(51,1,1),op(57),drop,mark,ret],{bindingRows:[{name:'$c'},{name:'@_',flags:10},{name:'%h',flags:4}]});run(f);assert.equal(stdout(f),perl('my %h;my $c=sub{$_[0]=9};$c->($h{x});print $h{x};'));
});

// Prepare an anonymous function definition and connect its ID to ANONCODE
// operands. The capture list is compile metadata; values are captured by the
// handler when that OP executes, never by this fixture factory.
function defineAnonymous(entry,{captures=[],patch=[],parent=0}={}) {
 return `${set('FN32_NAME',0)}\n${typeof parent==='string'?load(parent)+'\n'+save('FN32_PARENT'):set('FN32_PARENT',parent)}\nLD A,1\nLD (FN32_FLAGS),A
${load('0xE800')}\nCALL function32_new\nJP C,failed\n${save('probe_work+20')}
${load('probe_ops+'+entry*4)}\n${save('FN32_ENTRY')}\n${save('FN32_ROOT')}\n${set('FN32_LOCATION',0)}\n${load('probe_work+20')}\nCALL function32_define\nJP C,failed
${captures.map(i=>`${load('probe_bindings+'+i*4)}\n${save('FN32_BINDING')}\n${load('probe_work+20')}\nCALL function32_capture_add\nJP C,failed`).join('\n')}
${patch.map(i=>`${load('probe_ops+'+i*4)}\nCALL op32_view\nJP C,failed\nLD DE,16\nADD HL,DE\nEX DE,HL\nLD HL,probe_work+20\nLD BC,4\nLDIR`).join('\n')}`;
}

test('ANONCODE captures the current lexical value and keeps it after the declaring block leaves',()=>{
 const main=[b(5,0),{kind:15,operand:1},constant(0),b(5,1,1),op(33),b(6,0),{kind:16,operand:1},b(3),mark,op(34),...print,b(3),mark,op(34),...print,statement];main[main.length-1]={...main.at(-1),next:null};
 const body=[b(13,1),mark,b(3,1),ret];
 const f=program([0],[...main,...body],{bindingRows:[{name:'$c'},{name:'$n',scope:1}],beforeContext:defineAnonymous(main.length,{captures:[1],patch:[4]})});run(f);assert.equal(stdout(f),perl('my $c;{my $n=0;$c=sub{++$n;return $n};}print scalar $c->();print scalar $c->();'));
});

test('closures created by separate factory calls retain distinct lexical activations',()=>{
 const main=[b(3),mark,op(34),b(5,2,1),b(3),mark,op(34),b(5,3,1),b(3,2),mark,op(34),...print,b(3,3),mark,op(34),...print,b(3,2),mark,op(34),...print,statement];
 const factory=[constant(0),b(5,4,1),mark,op(33),ret],body=[b(13,4),mark,b(3,4),ret];
 const f=callProgram([0],main,[...factory,...body],{bindingRows:[{name:'$c'},{name:'@_',flags:10},{name:'$a'},{name:'$b'},{name:'$n'}],nestedSetup:defineAnonymous(main.length+factory.length,{captures:[4],patch:[main.length+3],parent:'probe_work+0'})});run(f);assert.equal(stdout(f),perl('my $c=sub{my $n=0;return sub{++$n;return $n}};my $a=$c->();my $b=$c->();print scalar $a->();print scalar $b->();print scalar $a->();'));
});

test('an anonymous closure carries an inherited outer capture through an intermediate call',()=>{
 const main=[b(3),mark,op(34),b(5,2,1),b(3,2),mark,op(34),...print,b(3,2),mark,op(34),...print,statement];
 const factory=[mark,op(33),ret],body=[b(13,3),mark,b(3,3),ret];
 const f=callProgram([],main,[...factory,...body],{bindingRows:[{name:'$c'},{name:'@_',flags:10},{name:'$a'},{name:'$n'}],captures:[3],nestedSetup:defineAnonymous(main.length+factory.length,{captures:[3],patch:[main.length+1],parent:'probe_work+0'})});run(f);assert.equal(stdout(f),perl('my $n;my $c=sub{return sub{++$n;return $n}};my $a=$c->();print scalar $a->();print scalar $a->();'));
});

test('anonymous closure allocation failure leaves its lexical owner intact and all memory releasable',()=>{
 const main=[constant(0),b(5,0,1),op(33),drop,statement];main[main.length-1]={...main.at(-1),next:null};
 const f=program([3],[...main,mark,b(3,0),ret],{bindingRows:[{name:'$n'}],beforeContext:defineAnonymous(main.length,{captures:[0],patch:[2]}),before:set('V32_NAMESPACE+4',0xFFFFFFFF)});live(f);const context=record(f,'X32_NAMESPACE',storedId(f,0xE804));assert.equal(u32(f.memory.peekPhysical(context[0]+context[1]*256,8,4)),storedId(f,f.symbols.PROBE_OPS+8));assert.equal(record(f,'V32_NAMESPACE',0xFFFFFFFF)[0],1);run(f,7);
});

test('a code reference switches the executing unit and restores the caller unit on return',()=>{
 const before=`${load('0xE804')}\nCALL exec32_view
CALL unit32_new\nJP C,failed\n${save('probe_work+24')}
${['probe_work+36','probe_work+40','probe_work+44'].map(p=>`${load('probe_work+24')}\nCALL unit32_new_op\nJP C,failed\n${save(p)}`).join('\n')}
LD BC,43\nCALL sv32_make_iv\nJP C,failed\n${save('probe_work+52')}\n${save('U32_VALUE')}\n${load('probe_work+24')}\nCALL unit32_constant\nJP C,failed\n${save('probe_work+48')}\nCALL sv32_release\nJP C,failed\n${load('probe_work+52')}\nCALL sv32_release\nJP C,failed
${[['probe_work+36',53,'probe_work+40'],['probe_work+40',1,'probe_work+44'],['probe_work+44',31,0]].map(([p,kind,next])=>`${load(p)}\nCALL op32_view\nJP C,failed\nLD (HL),${kind}\n${next?`LD DE,4\nADD HL,DE\nEX DE,HL\nLD HL,${next}\nLD BC,4\nLDIR`:''}`).join('\n')}
${load('probe_work+40')}\nCALL op32_view\nLD DE,16\nADD HL,DE\nEX DE,HL\nLD HL,probe_work+48\nLD BC,4\nLDIR
${set('FN32_NAME',0)}\n${set('FN32_PARENT',0)}\nLD A,1\nLD (FN32_FLAGS),A\n${load('probe_work+24')}\nCALL function32_new\nJP C,failed\n${save('probe_work+0')}
${load('probe_work+36')}\n${save('FN32_ENTRY')}\n${save('FN32_ROOT')}\n${set('FN32_LOCATION',0)}\n${load('probe_work+0')}\nCALL function32_define\nJP C,failed\n${load('probe_work+0')}\nCALL cv32_from_function\nJP C,failed\n${save('probe_work+4')}
CALL sv32_make_rv\nJP C,failed\n${save('probe_work+8')}\n${save('C32_VALUE')}\n${load('probe_bindings')}\n${save('C32_BINDING')}\nLD HL,(X32_PAD_ID)\nLD DE,(X32_PAD_ID+2)\nCALL pad32_set\nJP C,failed
${load('probe_work+4')}\nCALL sv32_release\nJP C,failed\n${load('probe_work+8')}\nCALL sv32_release\nJP C,failed\n${load('probe_work+24')}\nCALL unit32_release\nJP C,failed\nLD HL,12\nCALL exec32_map`;
 const f=program([9],[b(3),mark,op(34),...print,constant(0),...print,statement],{bindingRows:[{name:'$c'}],before});run(f);assert.equal(stdout(f),'439');
});

function defineNamed(name,entry,{captures=[],patch=[],slot='probe_work+64',parent=0,owns=[]}={}) {
 return `${value(name)}\nJP C,failed\n${save('probe_work+60')}\nCALL sv32_view\nCALL sv32_payload_id\n${save('FN32_NAME')}
${typeof parent==='string'?load(parent)+'\n'+save('FN32_PARENT'):set('FN32_PARENT',parent)}\nXOR A\nLD (FN32_FLAGS),A
${load('0xE800')}\nCALL function32_new\nJP C,failed\n${save(slot)}\n${load('probe_work+60')}\nCALL sv32_release\nJP C,failed
${load('probe_ops+'+entry*4)}\n${save('FN32_ENTRY')}\n${save('FN32_ROOT')}\n${set('FN32_LOCATION',0)}\n${load(slot)}\nCALL function32_define\nJP C,failed
${captures.map(i=>`${load('probe_bindings+'+i*4)}\n${save('FN32_BINDING')}\n${load(slot)}\nCALL function32_capture_add\nJP C,failed`).join('\n')}
${owns.map(i=>`${load('probe_bindings+'+i*4)}\nCALL binding32_view\nJP C,failed\nLD DE,8\nADD HL,DE\nEX DE,HL\nLD HL,${slot}\nLD BC,4\nLDIR`).join('\n')}
${patch.map(i=>`${load('probe_ops+'+i*4)}\nCALL op32_view\nJP C,failed\nLD DE,16\nADD HL,DE\nEX DE,HL\nLD HL,${slot}\nLD BC,4\nLDIR`).join('\n')}`;
}
function namedProgram(values,main,bodies,prepare,settings={}) {
 main=main.map(r=>({...r}));main[main.length-1]={...main.at(-1),next:null};
 return program(values,[...main,...bodies],{beforeContext:prepare(main.length),...settings});
}

test('ENTERSUB resolves a named CV prepared from unit metadata',()=>{
 const main=[mark,op(30),...print,statement];
 const f=namedProgram([43],main,[mark,constant(0),ret],entry=>defineNamed('f',entry,{patch:[1]}));run(f);assert.equal(stdout(f),perl('sub f{return 43}print scalar f();'));
});

test('CODEREF returns a separate scalar wrapper around the named CV',()=>{
 const main=[op(85),constant(0),op(57,1),drop,mark,op(30),...print,statement];
 const f=namedProgram([null,43],main,[mark,constant(1),ret],entry=>defineNamed('f',entry,{patch:[0,5]}));run(f);assert.equal(stdout(f),perl('sub f{return 43}sub clear{$_[0]=undef}clear(\\&f);print scalar f();'));
});

test('the final named definition replaces earlier definitions before execution',()=>{
 const main=[mark,op(30),...print,statement],first=[mark,constant(0),ret],second=[mark,constant(1),ret];
 const f=namedProgram([4,7],main,[...first,...second],entry=>defineNamed('f',entry,{patch:[1]})+'\n'+defineNamed('f',entry+first.length,{slot:'probe_work+68'}));run(f);assert.equal(stdout(f),perl('sub f{return 4}sub f{return 7}print scalar f();'));
});

test('a root lexical seed is shared with an early named call and initialized by its later declaration',()=>{
 const main=[mark,op(30),...print,constant(0),b(5,0,1),mark,op(30),...print,statement],body=[b(13,0),mark,b(3,0),ret];
 const f=namedProgram([4],main,body,entry=>defineNamed('f',entry,{captures:[0],patch:[1,7]}),{bindingRows:[{name:'$n'}]});run(f);assert.equal(stdout(f),perl('print scalar f();my $n=4;sub f{++$n;return $n}print scalar f();'));
});

test('sibling named subs share the same initial lexical scalar',()=>{
 const main=[mark,op(30),...print,mark,op(30),...print,statement],body=[b(13,0),mark,b(3,0),ret];
 const f=namedProgram([],main,[...body,...body],entry=>defineNamed('f',entry,{captures:[0],patch:[1]})+'\n'+defineNamed('g',entry+body.length,{captures:[0],patch:[5],slot:'probe_work+68'}),{bindingRows:[{name:'$n'}]});run(f);assert.equal(stdout(f),perl('print scalar f();print scalar g();my $n;sub f{++$n;return $n}sub g{++$n;return $n}'));
});

test('a nested named sub retains its parent first activation across later parent calls',()=>{
 const main=[mark,op(30),...print,mark,op(30),...print,mark,op(30),...print,statement];
 const outer=[constant(0),b(5,0,1),b(13,0),mark,mark,op(30),ret],inner=[b(13,0),mark,b(3,0),ret];
 const f=namedProgram([0],main,[...outer,...inner],entry=>defineNamed('outer',entry,{patch:[1,5],owns:[0]})+'\n'+defineNamed('inner',entry+outer.length,{captures:[0],patch:[9,entry+5],slot:'probe_work+68',parent:'probe_work+64'}),{bindingRows:[{name:'$n'}]});run(f);assert.equal(stdout(f),perl('sub outer{my $n=0;sub inner{++$n;return $n}++$n;return inner()}print scalar outer();print scalar outer();print scalar inner();'));
});

for(const namespace of ['VC_NAMESPACE','V32_NAMESPACE'])test(`named preparation failure in ${namespace} leaves context ownership releasable`,()=>{
 const f=namedProgram([43],[mark,op(30),drop,statement],[mark,constant(0),ret],entry=>defineNamed('f',entry,{patch:[1]}),{before:set(namespace+'+4',0)});run(f,7);
});

test('a repeated root declaration creates a fresh scalar after the named capture consumed its seed',()=>{
 const block=[{kind:15,operand:1},constant(0),b(5,0,1),mark,op(30),...print,{kind:16,operand:1}];
 const main=[...block,...block,mark,op(30),...print,statement];
 const f=namedProgram([0],main,[b(13,0),mark,b(3,0),ret],entry=>defineNamed('f',entry,{captures:[0],patch:[4,block.length+4,block.length*2+1]}),{bindingRows:[{name:'$n',scope:1}]});run(f);assert.equal(stdout(f),perl('for(1..2){my $n=0;sub f{++$n;return $n}print scalar f()}print scalar f();'));
});

test('a named sub within an anonymous prototype gets independent initial storage',()=>{
 const main=[b(3),mark,op(34),...print,b(3),mark,op(34),...print,mark,op(30),...print,statement];
 const outer=[constant(0),b(5,1,1),mark,mark,op(30),ret],inner=[b(13,1),mark,b(3,1),ret];
 const owner=`${load('probe_bindings+4')}\nCALL binding32_view\nLD DE,8\nADD HL,DE\nEX DE,HL\nLD HL,probe_work+0\nLD BC,4\nLDIR`;
 const f=callProgram([4],main,[...outer,...inner],{bindingRows:[{name:'$c'},{name:'$n'}],before:owner+'\n'+defineNamed('inner',main.length+outer.length,{parent:'probe_work+0',captures:[1],patch:[11,main.length+4]})});run(f);assert.equal(stdout(f),perl('my $c=sub{my $n=4;sub inner{++$n;return $n}return inner()};print scalar $c->();print scalar $c->();print scalar inner();'));
});

test('children of a redefined parent share the old binding without assigning it to the replacement parent',()=>{
 const main=[mark,op(30),...print,mark,op(30),...print,statement],empty=[leave],child=[b(13,0),mark,b(3,0),ret];
 const f=namedProgram([],main,[...empty,...child,...child,...empty],entry=>defineNamed('outer',entry,{owns:[0]})+'\n'+defineNamed('f',entry+1,{captures:[0],parent:'probe_work+64',slot:'probe_work+68',patch:[1]})+'\n'+defineNamed('g',entry+1+child.length,{captures:[0],parent:'probe_work+64',slot:'probe_work+72',patch:[5]})+'\n'+defineNamed('outer',entry+1+2*child.length,{slot:'probe_work+76'}),{bindingRows:[{name:'$n'}]});run(f);assert.equal(stdout(f),perl('sub outer{my $n;sub f{++$n;return $n}sub g{++$n;return $n}}sub outer{}print scalar f();print scalar g();'));
});

test('a seeded lexical AV preserves identity when its declaration clears earlier contents',()=>{
 const assignment=[mark,constant(0),op(59),mark,b(55,0,4),op(58),drop];
 const main=[mark,op(30),...print,...assignment,mark,op(30),...print,statement];
 const body=[mark,constant(1),b(55,0),op(60),drop,mark,b(50,0),ret];
 const f=namedProgram([4,7],main,body,entry=>defineNamed('f',entry,{captures:[0],patch:[1,4+assignment.length+1]}),{bindingRows:[{name:'@a',flags:2}]});run(f);assert.equal(stdout(f),perl('print scalar f();my @a=(4);sub f{push @a,7;return scalar @a}print scalar f();'));
});

test('a seeded lexical HV preserves identity when its declaration replaces earlier contents',()=>{
 const assignment=[mark,constant(0),constant(1),op(59),mark,b(71,0,4),op(58),drop];
 const main=[mark,op(30),...print,...assignment,mark,op(30),...print,statement];
 const body=[constant(3),constant(2),b(70,0,1),op(57),drop,mark,b(69,0),ret];
 const f=namedProgram(['x',4,'y',7],main,body,entry=>defineNamed('f',entry,{captures:[0],patch:[1,4+assignment.length+1]}),{bindingRows:[{name:'%h',flags:4}]});run(f);assert.equal(stdout(f),perl('print scalar f();my %h=(x=>4);sub f{$h{y}=7;return scalar %h}print scalar f();'));
});

test('a never-invoked parent releases its first-activation pad when the environment is destroyed',()=>{
 const main=[mark,op(30),...print,statement],outer=[leave],inner=[b(13,0),mark,b(3,0),ret];
 const f=namedProgram([],main,[...outer,...inner],entry=>defineNamed('outer',entry,{owns:[0]})+'\n'+defineNamed('inner',entry+outer.length,{parent:'probe_work+64',slot:'probe_work+68',captures:[0],patch:[1]}),{bindingRows:[{name:'$n'}]});run(f);assert.equal(stdout(f),perl('sub outer{my $n;sub inner{++$n;return $n}}print scalar inner();'));
});

for(const namespace of ['V32_NAMESPACE','VC_NAMESPACE'])for(const budget of [1,3,5,6])test(`named capture initialization recovers ownership with a budget of ${budget} ${namespace} allocations`,()=>{
 const f=namedProgram([4],[mark,op(30),...print,constant(0),b(5,0,1),statement],[b(13,0),mark,b(3,0),ret],entry=>defineNamed('f',entry,{captures:[0],patch:[1]}),{bindingRows:[{name:'$n'}],before:set(namespace+'+4',0x100000000-budget)});run(f,7);
});

test('failure before call-frame publication preserves the named parent first-activation pad',()=>{
 const main=[mark,op(30),drop,statement],outer=[leave],inner=[b(13,0),mark,b(3,0),ret];
 const f=namedProgram([],main,[...outer,...inner],entry=>defineNamed('outer',entry,{owns:[0],patch:[1]})+'\n'+defineNamed('inner',entry+1,{parent:'probe_work+64',slot:'probe_work+68',captures:[0]}),{bindingRows:[{name:'$n'}]});
 f.machine.advance(100_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.CALL32_CONTEXT&&m.memory.locate(f.symbols.CALL32_CONTEXT).page===f.image.kernel.symbolPages.CALL32_CONTEXT+((f.symbols.CALL32_CONTEXT>>>12)-2));
 assert.equal(f.machine.cpu.getState().registers.pc,f.symbols.CALL32_CONTEXT);
 for(let i=0;i<4;i++)f.memory.write(f.symbols.VC_NAMESPACE+4+i,0);
 live(f);assert.equal(f.memory.read(0xE820),7);
 const context=record(f,'X32_NAMESPACE',storedId(f,0xE804)),globals=record(f,'V32_NAMESPACE',u32(context,16)),entries=record(f,'VC_NAMESPACE',u32(globals,8)),bytes=buffer(f,u32(entries,8));
 let parent;
 for(let i=0;i<u32(entries);i++)if(Buffer.from(buffer(f,u32(bytes,i*8))).toString()==='outer'){
  const gv=record(f,'V32_NAMESPACE',u32(bytes,i*8+4)),gp=record(f,'V32_NAMESPACE',u32(gv,12)),v=record(f,'VC_NAMESPACE',u32(gp,8)),slots=buffer(f,u32(v,8)),rv=record(f,'V32_NAMESPACE',u32(slots,12));parent=record(f,'V32_NAMESPACE',u32(rv,8));
 }
 assert.ok(parent);assert.notEqual(u32(parent,28),0);run(f,7);
});

test('a later unit replaces a named definition while an escaped old CV keeps its original unit alive',()=>{
 const main=[op(85),b(6,0),mark,op(30),...print,statement],body=[mark,constant(0),ret];main[main.length-1]={...main.at(-1),next:null};
 const second=[b(3,0),mark,op(34),...print,mark,op(30),...print,statement];second[second.length-1]={...second.at(-1),next:null};
 const after=`${load('0xE804')}\nCALL exec32_view\nLD HL,(X32_GLOBAL_ID)\nLD DE,(X32_GLOBAL_ID+2)\n${save('X32_GLOBAL_INPUT')}\n${save('probe_work+32')}\nCALL sv32_retain\nJP C,failed\nLD HL,12\nCALL exec32_map\n${load('0xE804')}\nCALL exec32_delete\nJP C,failed
CALL unit32_new\nJP C,failed\n${save('0xE800')}\n${literals([2])}\n${bindings([{name:'$old',flags:1}])}\n${ops([...second,...body]).replaceAll('factory_','unit_b_factory_')}\n${defineNamed('f',second.length,{patch:[6]})}
${load('0xE800')}\nCALL exec32_new\nJP C,failed\n${save('0xE804')}\n${load('0xE800')}\nCALL unit32_release\nJP C,failed\n${load('probe_work+32')}\nCALL sv32_release\nJP C,failed\n${set('X32_GLOBAL_INPUT',0)}
LD IX,0x1234\nLD IY,0xABCD\n${load('0xE804')}\nCALL exec32_run\nLD (0xE820),A\nLD (0xE824),IX\nLD (0xE826),IY`;
 const f=program([1],[...main,...body],{opSlots:second.length+body.length,bindingRows:[{name:'$old',flags:1}],beforeContext:defineNamed('f',main.length,{patch:[0,3]}),after});run(f);assert.equal(stdout(f),'112');
});

for(const [name,body,source] of [['empty sub',[leave],''],['empty return',[mark,ret],'return;'],['empty block',[{kind:15,operand:1},{kind:16,operand:1},leave],'{;}']])test(`an ${name} supplies a writable undef temporary in scalar context`,()=>{
 const f=callProgram([9],[b(3),mark,op(34),constant(0),op(57,1),...print,statement],body);run(f);assert.equal(stdout(f),perl(`my $c=sub{${source}};my $g=sub{$_[0]=9;print $_[0]};$g->(scalar $c->());`));
});

for(const flags of [0,1,3])test(`WARN records the implicit sub return in context ${flags}`,()=>{
 const main=flags===3?[mark,b(3),mark,op(34,flags),op(2,16),drop,statement]:[b(3),mark,op(34,flags),...print,statement];
 const f=callProgram(['warning\n'],main,[constant(0),{kind:25,operand:1},leave]);run(f);
 assert.equal(Buffer.from(f.machine.stderr).toString(),'warning\n');assert.equal(stdout(f),flags===1?'':'1');
 assert.equal(stdout(f),perl(flags===3?'my $c=sub{warn "warning\\n"};print $c->();':flags===0?'my $c=sub{warn "warning\\n"};print scalar $c->();':'my $c=sub{warn "warning\\n"};$c->();'));
});

test('DIE inside a sub retains its call frame and local values until explicit context deletion',()=>{
 const main=[b(3),mark,op(34),...print,statement];
 const f=callProgram([7,'stop\n'],main,[constant(0),b(5,1,1),statement,constant(1),{kind:26,operand:1},leave],{bindingRows:[{name:'$c'},{name:'$local'}]});
 live(f);assert.equal(f.memory.read(0xE820),35);
 const c=record(f,'X32_NAMESPACE',storedId(f,0xE804)),state=f.memory.peekPhysical(c[0]|c[1]<<8,0,4096),frames=record(f,'VC_NAMESPACE',u32(state,0x190));
 assert.equal(u32(frames,0),1);assert.equal(record(f,'V32_NAMESPACE',u32(state,0x194))[0],3);
 const pad=record(f,'V32_NAMESPACE',u32(state,0x80)),entries=buffer(f,u32(record(f,'VC_NAMESPACE',u32(pad,8)),8));
 assert.equal(record(f,'V32_NAMESPACE',u32(entries,4))[8],7);
 run(f,35);assert.equal(Buffer.from(f.machine.stderr).toString(),'stop\n');assert.equal(stdout(f),'');
});

const loopEdges=rows=>rows.map(([row,offset,target])=>`${load('probe_ops+'+row*4)}\nCALL op32_view\nJP C,failed\nLD DE,${offset}\nADD HL,DE\nEX DE,HL\nLD HL,probe_ops+${target*4}\nLD BC,4\nLDIR`).join('\n');
for(const control of [0,1,2])test(`loop control ${control} unwinds an intervening sub before leaving caller scopes`,()=>{
 const main=[constant(0),b(6,1),statement,{kind:65,jump:4},b(3,1),constant(1),op(19),{kind:23,jump:16},{kind:15,operand:1},b(3),mark,op(34,1),drop,statement,op(16),{kind:24,next:4},op(67),b(3,1),...print,statement];
 const body=[b(13,1),b(3,1),...print,b(3,1),constant(2),op(19),{kind:23,jump:main.length+9},op(68,control),mark,ret];
 const f=callProgram([0,3,2],main,body,{bindingRows:[{name:'$c'},{name:'$n',flags:1}],beforeContext:loopEdges([[3,8,7],[3,24,16]])});run(f);
 assert.equal(stdout(f),perl(`$n=0;my $c=sub{++$n;print $n;${['last','next','redo'][control]} if $n<2;return;};while($n<3){$c->()}print $n;`));
});
for(const fatal of [false,true])test(`${fatal?'DIE':'RETURN'} inside a sub's foreach preserves and then releases the saved iterator owner`,()=>{
 const main=[b(3),mark,op(34),...print,statement],start=main.length;
 const tail=fatal?[constant(3),{kind:26,operand:1}]:[mark,b(3,1),ret];
 const exit=start+8+tail.length;
 const body=[constant(0),b(5,1,1),statement,mark,constant(1),constant(2),b(65,1,1),{kind:66,next:exit},...tail,op(67),leave];
 const f=callProgram([9,1,2,'stop\n'],main,body,{bindingRows:[{name:'$c'},{name:'$i'}],beforeContext:loopEdges([[start+6,24,start+7],[start+7,8,start+8]])});run(f,fatal?35:0);
 assert.equal(stdout(f),fatal?'':perl('my $c=sub{my $i=9;for $i(1,2){return $i}};print scalar $c->();'));
 assert.equal(Buffer.from(f.machine.stderr).toString(),fatal?'stop\n':'');
});

for(const mode of [0,1])test(`RETURN inside ${mode?'grep':'map'} discards a pending outer expression in the exiting sub`,()=>{
 const main=[b(3),mark,op(34),...print,statement],e=main.length;
 const body=[constant(0),mark,constant(1),b(92,1,mode),{kind:93,next:e+10},{kind:15,flags:16,operand:42},mark,constant(2),ret,{kind:16,next:e+4},op(7),drop,leave];
 const f=callProgram([99,1,7],main,body,{bindingRows:[{name:'$c'},{name:'$_',flags:1}],beforeContext:loopEdges([[e+4,8,e+5]])});run(f);assert.equal(stdout(f),perl(`my $c=sub{99+scalar(${mode?'grep':'map'} {return 7} (1))};print scalar $c->();`));
});

test('sort comparator wantarray stays undef inside a sub called in list context',()=>{
 const main=[mark,b(3),mark,op(34,3),op(2,16),drop,statement],e=main.length;
 const body=[mark,mark,constant(0),constant(1),constant(2),b(92,1,66),{kind:93,next:e+12},{kind:15,flags:16,operand:42},op(64),op(39),op(94),{kind:16,next:e+6},ret];
 const f=callProgram([3,1,2],main,body,{bindingRows:[{name:'$c'},{name:'$a',flags:1},{name:'$b',flags:1}],beforeContext:loopEdges([[e+6,8,e+7]])+`\n${load('probe_ops+'+(e+5)*4)}\nCALL op32_view\nLD DE,24\nADD HL,DE\nEX DE,HL\nLD HL,probe_bindings+8\nLD BC,4\nLDIR`});run(f);assert.equal(stdout(f),perl('my $c=sub{return sort {defined wantarray} (3,1,2)};print $c->();'));
});

test('an inherited call in a sort comparator receives scalar context and returns to that comparator',()=>{
 // A named helper sees scalar wantarray even though the outer call is list.
 const main=[mark,b(3),mark,op(34,3),op(2,16),drop,statement],e=main.length;
 const body=[mark,mark,constant(0),constant(1),b(92,1,66),{kind:93,next:e+11},{kind:15,flags:16,operand:42},mark,op(30,2),op(94),{kind:16,next:e+5},ret];
 const helperEntry=e+body.length,helper=[mark,op(64),op(39),ret];
 const f=callProgram([2,1],main,[...body,...helper],{bindingRows:[{name:'$c'},{name:'$a',flags:1},{name:'$b',flags:1}],beforeContext:loopEdges([[e+5,8,e+6]])+`\n${load('probe_ops+'+(e+4)*4)}\nCALL op32_view\nLD DE,24\nADD HL,DE\nEX DE,HL\nLD HL,probe_bindings+8\nLD BC,4\nLDIR`,before:defineNamed('compare_context',helperEntry,{patch:[e+8]})});run(f);assert.equal(stdout(f),perl('sub compare_context{return defined wantarray}my $c=sub{return sort {compare_context()} (2,1)};print $c->();'));
});
