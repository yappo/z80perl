import test,{after} from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {assembleSource,runSource,inspectResult,symbolsOf} from '../../build/m19/tools.mjs';
import {ExecutionSession} from '../../build/m19/session.mjs';
import {execute,comparePerl,save,observations,image,abi,word} from './helpers.mjs';

// Audit counts and the entire free list after a completed CPU operation.
// This reads memory only; it never performs interpreter memory management.
function poolInvariant(r,s=abi){
 const m=r.memory,w=a=>word(m,a),free=new Set();let id=w(s.POOL_FREE_HEAD);
 while(id){
  assert.ok(id>=257&&id<257+s.POOL_CAPACITY);assert.ok(!free.has(id),'free-list cycle');free.add(id);
  const a=s.POOL_BASE+(id-257)*8;assert.equal(m[a],255);assert.equal(w(a+6),0);id=w(a+2);
 }
 let live=0;
 for(let i=0;i<s.POOL_CAPACITY;i++){
  const a=s.POOL_BASE+i*8;
  if(free.has(257+i))continue;
  assert.ok(m[a]<=2,'allocated SV tag');assert.ok(w(a+6)>0,'allocated SV has owner');live++;
 }
 assert.equal(w(s.POOL_LIVE),live);assert.equal(live+free.size,s.POOL_CAPACITY);
 return {live,free:free.size,highWater:w(s.POOL_HIGH_WATER)};
}
const metadata={stage:'M19',symbols:abi,origin:image.origin,entry:image.entry,perl:'5.44.0',binarySha256:'test-image'};
function finish(s){while(s.status==='running')s.advance();return s.snapshot();}
const cases=[
 ['copy-IV','my $a=3;my $b=$a;$a++;$b--;print $a,",",$b;','4,2'],
 ['self-assignment','my $a=3;$a=$a;$a++;print $a;','4'],
 ['undef-copy','my $u;my $v=$u;$u++;print $u,"[",$v,"]";','1[]'],
 ['global-copy','$a=7;$b=$a;$a--;print $a,",",$b;','6,7'],
 ['copy-PV',"my $a='abc';my $b=$a;$a=4;print $a,$b;",'4abc'],
 ['PV-IV-undef',"my $a='abc';my $u;$a=$a;print $a;$a=9;$a++;print $a;$a=$u;print '[',$a,']';",'abc10[]'],
 ['leave-and-copy',"my $b;if(1){my $a='abc';$b=$a;}print $b;",'abc'],
 ['repeated-redeclare',"my $i=0;while($i<100){my $a='x';my $b=$a;$a=$a;$a=$i;$b=$a+1;$i++;}print $i;",'100'],
 ['undeclared-read-no-owner',"print '[',$missing,']';if($missing){die 'bad';}my $x=$missing;print '[',$x,']';",'[][]'],
 ['shadowing-before-init',"$x=7;if(1){my $x=$x;print $x;$x=9;}print $x;",'77'],
];
for(const [name,source,stdout]of cases)test('ownership source: '+name,()=>{
 const {r,o}=execute(name,source,{stdout});comparePerl(name,source,stdout);poolInvariant(r);
 const bound=[...o.pads,...o.globals].filter(p=>p.value.id);
 assert.equal(o.pool.live,bound.length);
 assert.equal(new Set(bound.map(p=>p.value.id)).size,bound.length,'copy must not alias SVs');
 assert.ok(o.dynamicSVs.every(v=>v.refcount===1));
 observations.push({name,pool:o.pool,dynamicSVs:o.dynamicSVs});
});
test('compile creates bindings but no runtime SV; GV read and first write are distinct',()=>{
 const source='print $u;my $x; $u++;print $u;';
 const s=new ExecutionSession(metadata,image.binary,source);s.start('compile');let o=finish(s);
 assert.equal(o.pool.live,0);assert.equal(o.pads.length,1);assert.equal(o.globals.length,1);
 assert.ok(o.pads.every(p=>!p.bound));assert.ok(o.globals.every(g=>!g.materialized));poolInvariant(s.machine.result());
 const snapshots=[];
 while(!s.machine.done){s.start('op');o=finish(s);poolInvariant(s.machine.result());snapshots.push({op:o.currentOp,pool:o.pool,values:o.valueStack,pads:o.pads,globals:o.globals});}
 assert.equal(o.stdout,'1');assert.equal(o.pool.live,2);assert.ok(snapshots.some(p=>p.values.includes(0)&&p.pool.live===0));
 observations.push({name:'parse-and-first-write',source,snapshots});
});
test('stack owns each occurrence; consumption restores the pad owner count',()=>{
 const source='my $a=3;print $a,$a,$a+$a;';const s=new ExecutionSession(metadata,image.binary,source);s.start('compile');finish(s);
 const samples=[];
 while(!s.machine.done){
  s.start('op');const o=finish(s);poolInvariant(s.machine.result());
  const a=o.pads[0].value;
  if(a.id){assert.equal(a.refcount,1+o.valueStack.filter(id=>id===a.id).length);}
  samples.push({op:o.currentOp,stack:o.valueStack,pool:o.pool,refcount:a.refcount});
 }
 assert.equal(s.snapshot().stdout,'336');assert.ok(samples.some(v=>v.refcount===5));
 observations.push({name:'stack-counts',source,samples});
});

// Alternate Z80 test entry calls the real runtime helpers and writes observations
// to a harness-only buffer. No source-level references/closures are claimed.
function helper(name,body,{code=0,maxTstates=20_000_000}={}){
 const base=fs.readFileSync('runtime/m19.asm','utf8').replace('JP m2_boot','JP ownership_test_boot').replace('ENTRY m2_boot','ENTRY ownership_test_boot');
 const source=base+`\nORG 0x6000\nownership_test_boot:\n DI\n LD SP,CPU_STACK_TOP\n CALL m3_init\n CALL sv_pool_slots_init\n CALL pv_storage_init\n LD HL,1\n LD (ERROR_LINE),HL\n LD HL,VALUE_BASE\n LD (VALUE_SP),HL\n LD (VALUE_HIGH_WATER),HL\n LD HL,SCOPE_BASE\n LD (SCOPE_SP),HL\n LD (SCOPE_HIGH_WATER),HL\n LD A,2\n OUT (PORT_PHASE),A\n${body}\n XOR A\n JP machine_exit\n`;
 const program=assembleSource(source,'runtime/m19-ownership-test.asm'),symbols=symbolsOf(program);
 const r=runSource('',{image:program,maxTstates,writableRanges:[
  [abi.IMAGE_HEADER,abi.SOURCE_LENGTH+2],[abi.NAME_BASE,abi.GLOBAL_END],[abi.VALUE_BASE,abi.VALUE_END],
  [0xC000,0xC100],[abi.VALUE_SP,abi.STATE_END],[abi.M2_STATE_BASE,abi.M2_STATE_END],
  [abi.M3_STATE_BASE,abi.M3_STATE_END],[abi.M9_STATE_BASE,abi.M9_STATE_END],[abi.M10_STATE_BASE,abi.M10_STATE_END],[abi.M11_STATE_BASE,abi.M11_STATE_END],[abi.M12_STATE_BASE,abi.M12_STATE_END],[abi.M13_STATE_BASE,abi.M13_STATE_END],[abi.M14_STATE_BASE,abi.M14_STATE_END],[abi.UNIT_BASE,abi.SEED_END],[abi.CALL_BASE,abi.CALL_END],[abi.FUNC_BASE,abi.FUNC_END],[abi.PAD_SAVE_BASE,abi.PAD_SAVE_END],[abi.HEAP_BASE,abi.HEAP_END],
  [abi.POOL_BASE,abi.COMPILE_SCOPE_END],[abi.CPU_STACK_MIN,65536]]});
 assert.equal(r.fault,null);assert.equal(r.termination,code?'abnormal':'normal');assert.equal(r.exitCode,code);assert.equal(r.state.registers.sp,abi.CPU_STACK_TOP);
 const pool=poolInvariant(r,symbols);
 observations.push({name,kind:'Z80 helper test',assembly:source,exitCode:r.exitCode,stderr:r.stderr.toString(),tstates:r.state.tstates,pool,
  cells:Array.from({length:16},(_,i)=>word(r.memory,0xC000+i*2))});return r;
}
test('another owner survives LEAVE, then the final release makes the same slot reusable',()=>{
 const r=helper('owner-survives-scope',`
 CALL sv_alloc
 LD (PAD_BASE+4),HL
 LD (0xC000),HL
 CALL sv_retain
 CALL resolve_sv
 LD DE,42
 CALL m3_write_iv
 LD HL,1
 LD (PAD_COUNT),HL
 LD (PAD_BASE+2),HL
 LD (SCOPE_BASE),HL
 LD HL,SCOPE_BASE+2
 LD (SCOPE_SP),HL
 LD IX,NAME_BASE
 CALL pp_leave
 LD HL,(0xC000)
 CALL sv_number
 LD (0xC002),HL
 LD HL,(0xC000)
 CALL resolve_sv
 LD DE,6
 ADD HL,DE
 LD E,(HL)
 INC HL
 LD D,(HL)
 LD (0xC004),DE
 LD HL,(PAD_BASE+4)
 LD (0xC006),HL
 LD HL,(0xC000)
 CALL sv_release
 LD HL,(POOL_LIVE)
 LD (0xC008),HL
 CALL sv_alloc
 LD (0xC00A),HL
 CALL sv_release`);
 assert.equal(word(r.memory,0xC002),42);assert.equal(word(r.memory,0xC004),1);assert.equal(word(r.memory,0xC006),0);
 assert.equal(word(r.memory,0xC008),0);assert.equal(word(r.memory,0xC000),word(r.memory,0xC00A));
});
test('my in a new scope activation allocates a new SV while a capture retains the old one',()=>{
 const r=helper('redeclaration-external-owner',`
 LD HL,1
 LD (PAD_COUNT),HL
 LD IX,NAME_BASE
 LD (IX+10),1
 LD (IX+11),1
 CALL pp_declare
 LD HL,(PAD_BASE+4)
 LD (0xC000),HL
 CALL sv_retain
 CALL resolve_sv
 LD DE,77
 CALL m3_write_iv
 LD HL,1
 LD (PAD_BASE+2),HL
 LD (SCOPE_BASE),HL
 LD HL,SCOPE_BASE+2
 LD (SCOPE_SP),HL
 CALL pp_leave
 CALL pp_declare
 LD HL,(PAD_BASE+4)
 LD (0xC002),HL
 CALL sv_number
 LD (0xC004),HL
 LD HL,(0xC000)
 CALL sv_number
 LD (0xC006),HL
 LD HL,(0xC000)
 CALL sv_release`);
 assert.notEqual(word(r.memory,0xC000),word(r.memory,0xC002));assert.equal(word(r.memory,0xC004),0);assert.equal(word(r.memory,0xC006),77);
 assert.equal(word(r.memory,abi.POOL_LIVE),1);
});
test('all 512 slots can be live, exhaustion is a defined error',()=>{
 const r=helper('pool-exhaustion',`
 LD BC,POOL_CAPACITY
ownership_fill:
 PUSH BC
 CALL sv_alloc
 POP BC
 DEC BC
 LD A,B
 OR C
 JP NZ,ownership_fill
 CALL sv_alloc`,{code:abi.E_POOL});
 assert.equal(word(r.memory,abi.POOL_LIVE),512);assert.equal(word(r.memory,abi.POOL_FREE_HEAD),0);
 assert.equal(r.stderr.toString(),'Z80 SV pool capacity error at case.pl line 1.\n');
});
test('release from a full pool restores every slot and permits allocation again',()=>{
 const r=helper('release-full-pool',`
 LD BC,POOL_CAPACITY
ownership_fill_again:
 PUSH BC
 CALL sv_alloc
 POP BC
 DEC BC
 LD A,B
 OR C
 JP NZ,ownership_fill_again
 LD HL,257
 LD BC,POOL_CAPACITY
ownership_release_all:
 CALL sv_release
 INC HL
 DEC BC
 LD A,B
 OR C
 JP NZ,ownership_release_all
 LD HL,(POOL_LIVE)
 LD (0xC000),HL
 CALL sv_alloc
 LD (0xC002),HL
 CALL sv_release`);
 assert.equal(word(r.memory,0xC000),0);assert.equal(word(r.memory,0xC002),768);
 assert.equal(word(r.memory,abi.POOL_HIGH_WATER),512);
});
test('retain reaches 65535 then errors without wrapping or changing the SV',()=>{
 const r=helper('reference-overflow',`
 CALL sv_alloc
 LD (0xC000),HL
 LD BC,65534
ownership_retain:
 CALL sv_retain
 DEC BC
 LD A,B
 OR C
 JP NZ,ownership_retain
 CALL sv_retain`,{code:abi.E_REFCOUNT,maxTstates:150_000_000});
 assert.equal(word(r.memory,abi.POOL_BASE+6),65535);assert.equal(word(r.memory,abi.POOL_LIVE),1);
 assert.equal(r.stderr.toString(),'Z80 SV reference count overflow at case.pl line 1.\n');
});
for(const action of ['sv_release','sv_retain','resolve_sv'])test('reject freed SV via '+action,()=>{
 const r=helper('freed-'+action,` CALL sv_alloc\n CALL sv_release\n CALL ${action}`,{code:abi.E_SV});
 assert.equal(word(r.memory,abi.POOL_LIVE),0);
});
for(const id of [769,65535])test('reject out-of-range SV '+id,()=>helper('invalid-'+id,` LD HL,${id}\n CALL sv_retain`,{code:abi.E_SV}));
test('shared undef and constants never enter the mutable pool',()=>{
 const r=helper('immutable-owners',`
 LD HL,0
 CALL sv_retain
 CALL sv_release
 LD HL,1
 LD (IMAGE_SV_COUNT),HL
 CALL sv_retain
 CALL sv_release`);
 assert.equal(word(r.memory,abi.POOL_LIVE),0);
});
after(()=>save('ownership'));
test('retained SV keeps its dynamic PV after LEAVE; final release frees both',()=>{
 const r=helper('PV-owner-survives-scope',`
 LD BC,3
 CALL pv_alloc
 LD (HL),97
 INC HL
 LD (HL),98
 INC HL
 LD (HL),99
 DEC HL
 DEC HL
 LD (0xC010),HL
 CALL sv_alloc
 LD (PAD_BASE+4),HL
 LD (0xC000),HL
 CALL sv_retain
 CALL resolve_sv
 LD (HL),SV_PV
 INC HL
 INC HL
 LD DE,(0xC010)
 LD (HL),E
 INC HL
 LD (HL),D
 INC HL
 LD (HL),3
 LD HL,1
 LD (PAD_COUNT),HL
 LD (PAD_BASE+2),HL
 LD (SCOPE_BASE),HL
 LD HL,SCOPE_BASE+2
 LD (SCOPE_SP),HL
 LD IX,NAME_BASE
 CALL pp_leave
 LD HL,(HEAP_LIVE)
 LD (0xC002),HL
 LD HL,(0xC000)
 CALL m10_string_view
 LD A,(HL)
 LD (0xC004),A
 LD HL,(0xC000)
 CALL sv_release
 LD HL,(HEAP_LIVE)
 LD (0xC006),HL
 LD HL,(HEAP_BASE)
 LD (0xC008),HL
 LD BC,3
 CALL pv_alloc
 LD (0xC00A),HL`);
 assert.equal(word(r.memory,0xC002),1);assert.equal(r.memory[0xC004],97);assert.equal(word(r.memory,0xC006),0);
 assert.equal(word(r.memory,0xC008),4096);assert.equal(word(r.memory,0xC00A),word(r.memory,0xC010));
});
