import test,{after} from 'node:test';
import assert from 'node:assert/strict';
import {assembleSource,runSource,inspectResult} from '../../build/m3/tools.mjs';
import {abi,word,save,observations,comparePerl} from './helpers.mjs';
const wr=(m,a,v)=>{m[a]=v&255;m[a+1]=v>>>8;};
const handlers=['','PP_CONST','PP_PRINT','PP_CONST','PP_CONST','PP_DECLARE','PP_SASSIGN','PP_ADD','PP_SUBTRACT','PP_MULTIPLY','PP_DIVIDE','PP_POSITIVE','PP_NEGATE','PP_INC','PP_DEC','PP_ENTER','PP_LEAVE'];
function fixture(name,ops,{setup='',prepareMemory,entry='JP boot',code=0,stdout='',message,maxTstates=20_000_000}={}){
 const probe=assembleSource('INCLUDE "runtime/m3.asm"\nORG 0x4000\nENTRY probe\nprobe: DI\nLD SP,CPU_STACK_TOP\nCALL m3_init\nLD HL,1\nLD (ERROR_LINE),HL\n'+setup+'\n'+entry+'\n');
 const r=runSource('',{image:probe,maxTstates,prepareMemory(m,s){
   wr(m,s.IMAGE_ENTRY,ops.length?1:0);wr(m,s.IMAGE_OP_COUNT,ops.length);wr(m,s.IMAGE_SV_COUNT,4);
   [10,20,30,42].forEach((v,i)=>{m.fill(0,s.SV_BASE+i*8,s.SV_BASE+(i+1)*8);m[s.SV_BASE+i*8]=1;wr(m,s.SV_BASE+i*8+2,v);});
   ops.forEach(([kind,operand=0,flags=0,next],i)=>{const a=s.OP_BASE+i*16;m.fill(0,a,a+16);m[a]=kind;m[a+1]=flags;wr(m,a+2,s[handlers[kind]]);wr(m,a+4,next??(i+1<ops.length?i+2:0));wr(m,a+10,operand);wr(m,a+12,7);});
   prepareMemory?.(m,s);
 }});
 observations.push({name,kind:'hand-built OP/helper probe; not parsed block syntax',stdout:[...r.stdout],stderr:r.stderr.toString(),code:r.exitCode,termination:r.termination,fault:r.fault,tstates:r.state.tstates,traceCount:r.traceCount});
 assert.equal(r.fault,null,name);assert.equal(r.termination,code?'abnormal':'normal',name);assert.equal(r.exitCode,code);
 if(stdout!==null)assert.equal(r.stdout.toString(),stdout,name);
 assert.equal(r.stderr.toString(),message??'');return r;
}
const padSetup='LD HL,3\nLD (PAD_COUNT),HL\nLD HL,1\nLD (GLOBAL_COUNT),HL\n'+
 [0,1,2].map((scope,i)=>`LD HL,1\nLD (PAD_BASE+${i*8}),HL\nLD HL,${scope}\nLD (PAD_BASE+${i*8+2}),HL\nLD HL,${257+i}\nLD (PAD_BASE+${i*8+4}),HL`).join('\n');
test('nested scope exit clears only owned slots; external writes and globals survive; reentry resets my',()=>{
 const r=fixture('scope-lifetime',[[1,1],[5,257,1],[15,1],[1,2],[5,258,1],[15,2],[1,3],[5,259,1],
  [1,4],[6,257],[13,385],[16],[3,258],[2,1],[16],[3,257],[4,385],[2,2],
  [15,1],[5,258],[3,258],[2,1],[13,258],[3,258],[2,1],[5,258],[3,258],[2,1],[16]],
  {setup:padSetup,stdout:'204211'});
 assert.equal(r.memory[abi.VARIABLE_BASE],1);assert.equal(word(r.memory,abi.VARIABLE_BASE+2),42);
 assert.equal(r.memory[abi.VARIABLE_BASE+8],0);assert.equal(r.memory[abi.VARIABLE_BASE+16],0);
 assert.equal(word(r.memory,abi.VARIABLE_BASE+128*8+2),1);
 assert.equal(word(r.memory,abi.SCOPE_SP),abi.SCOPE_BASE);
 assert.equal(word(r.memory,abi.SCOPE_HIGH_WATER)-abi.SCOPE_BASE,4);
 comparePerl('scope-reference', 'my $n=10; { my $inner=20; { my $nested=30; $n=42; $g++; } print $inner; } print $n,$g; { my $inner; print $inner; $inner++; print $inner; my $inner; print $inner; }', '204211');
});
test('compile-time lexical scope restores prior bindings without touching their values',()=>{
 const setup=`LD HL,1
LD (NAME_COUNT),HL
LD (NAME_ID),HL
LD HL,SOURCE_BASE
LD (NAME_BASE),HL
LD HL,1
LD (NAME_BASE+2),HL
CALL m3_resolve_name
CALL emit_id
CALL m3_declare_name
CALL emit_id
CALL m3_compile_enter
CALL m3_resolve_name
CALL emit_id
CALL m3_declare_name
CALL emit_id
CALL m3_compile_enter
CALL m3_declare_name
CALL emit_id
CALL m3_compile_leave
CALL m3_resolve_name
CALL emit_id
CALL m3_compile_leave
CALL m3_resolve_name
CALL emit_id
CALL m3_declare_name
CALL emit_id
XOR A
JP machine_exit
emit_id:
LD A,L
OUT (PORT_STDOUT),A
LD A,H
OUT (PORT_STDOUT),A
RET`;
 const r=fixture('compile-binding-scopes',[],{setup,entry:'',stdout:null,prepareMemory(m){m[abi.SOURCE_BASE]=120;}});
 assert.deepEqual([...r.stdout],[129,1,1,1,1,1,2,1,3,1,2,1,1,1,4,1]);
 assert.equal(word(r.memory,abi.PAD_COUNT),4);assert.equal(word(r.memory,abi.GLOBAL_COUNT),1);
 assert.equal(r.memory[abi.PAD_BASE+8+6],0);assert.equal(r.memory[abi.PAD_BASE+16+6],0);
 assert.equal(word(r.memory,abi.COMPILE_DEPTH),0);
});
test('leaving the only lexical scope restores global fallback',()=>{
 const setup=`LD HL,1
LD (NAME_COUNT),HL
LD (NAME_ID),HL
LD HL,SOURCE_BASE
LD (NAME_BASE),HL
LD HL,1
LD (NAME_BASE+2),HL
CALL m3_resolve_name
CALL m3_compile_enter
CALL m3_declare_name
CALL m3_compile_leave
CALL m3_resolve_name
LD A,L
OUT (PORT_STDOUT),A
LD A,H
OUT (PORT_STDOUT),A
XOR A
JP machine_exit`;
 const r=fixture('lexical-to-global',[],{setup,entry:'',stdout:null,prepareMemory(m){m[abi.SOURCE_BASE]=120;}});
 assert.deepEqual([...r.stdout],[129,1]);assert.equal(word(r.memory,abi.GLOBAL_COUNT),1);
 assert.equal(r.memory[abi.GLOBAL_BASE+4],0);
});
test('truth handles undef, integers, empty, string zero, and other strings without mutation',()=>{
 const setup='LD HL,7\nLD (IMAGE_SV_COUNT),HL\n'+Array.from({length:7},(_,i)=>`LD HL,${i+1}\nCALL sv_truth\nOUT (PORT_STDOUT),A`).join('\n')+'\nXOR A\nJP machine_exit';
 const r=fixture('truth-values',[],{setup,entry:'',stdout:null,prepareMemory(m,s){
  const values=[[0,0,0],[1,0,0],[1,65535,0],[2,s.CONST_BASE,0],[2,s.CONST_BASE,1],[2,s.CONST_BASE+1,2],[2,s.CONST_BASE+3,3]];
  m.set(Buffer.from('0000.0'),s.CONST_BASE);
  values.forEach(([tag,value,length],i)=>{const a=s.SV_BASE+i*8;m.fill(0,a,a+8);m[a]=tag;wr(m,a+2,value);wr(m,a+4,length);});
 }});
 assert.deepEqual([...r.stdout],[0,0,1,0,0,1,1]);
 assert.equal(r.memory[abi.SV_BASE],0);assert.equal(word(r.memory,abi.SV_BASE+16+2),65535);
});
test('scope stack boundary, underflow, and unbalanced exit terminate distinctly',()=>{
 const msg='Z80 scope stack error at case.pl line 7.\n';
 const r=fixture('scope-overflow',[[15,1,0,1]],{code:32,message:msg});
 assert.equal(word(r.memory,abi.SCOPE_SP),abi.SCOPE_END);
 assert.equal(r.memory[abi.SCOPE_END],0xa5);
 fixture('scope-underflow',[[16]],{code:32,message:msg});
 fixture('scope-unbalanced',[[15,1]],{code:32,message:msg});
});
test('temporary, name and compile scope allocators check their own capacities',()=>{
 for(const [name,setup,call,code,msg,guard] of [
  ['temp','LD HL,TEMP_CAPACITY\nLD (TEMP_COUNT),HL','m3_push_number',31,'temporary capacity error',abi.TEMP_END],
  ['name','LD HL,NAME_CAPACITY\nLD (NAME_COUNT),HL','m3_name_new',28,'name capacity error',abi.NAME_END],
  ['compile-scope','LD HL,1024\nLD (COMPILE_DEPTH),HL','m3_compile_enter',32,'scope stack error',abi.COMPILE_SCOPE_END],
 ]){
  const r=fixture(name+'-guard',[],{setup,entry:`CALL ${call}\nHALT`,code,message:`Z80 ${msg} at case.pl line 1.\n`});
  // NAME_END is another initialized table, the other boundaries are untouched.
  assert.equal(r.memory[guard],name==='name'?0:0xa5);
 }
});
test('hand-built dispatch rejects mismatched handlers and invalid writable targets',()=>{
 fixture('bad-handler',[[7]],{prepareMemory(m,s){wr(m,s.OP_BASE+2,s.PP_CONST);},code:3,message:'Z80 runtime error at case.pl line 7.\n'});
 fixture('constant-target',[[13,1]],{code:4,message:'Z80 runtime error at case.pl line 7.\n'});
 fixture('unallocated-pad',[[13,257]],{code:4,message:'Z80 runtime error at case.pl line 7.\n'});
});
after(()=>save('runtime'));
