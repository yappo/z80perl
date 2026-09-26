import test,{after} from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {execute,comparePerl,save,observations,abi,image,ownershipInvariant} from './helpers.mjs';
import {assembleSource,runSource} from '../../build/m20/tools.mjs';
import {ExecutionSession} from '../../build/m20/session.mjs';
for(const c of JSON.parse(fs.readFileSync('tests/m20/general-reference-cases.json')))test(c.name,()=>{
 execute(c.name,c.source,c);comparePerl(c.name,c.source,c.stdout,c);
});
test('numeric three-way comparison handles signed overflow independently',()=>{
 const values=[-32768,-1,0,1,32767];
 for(const a of values)for(const b of values)execute('ncmp-boundary',`print ${a}<=>${b};`,{stdout:String(a<b?-1:a>b?1:0)});
});
test('expression updates wrap on every operation',()=>{
 for(const [src,stdout] of [
 ['my $x=32767;print $x++,":",$x;', '32767:-32768'],
 ['my $x=-32768;print --$x;', '32767'],
 ['my $x=32767;my $y=($x+=1)/2;print $y;', '-16384'],
 ['my $x=-5;$x/=3;print $x;', '-1'],
 ['my $x=300;$x*=300;$x/=2;print $x;', '12232'],
 ])execute('wrap-expression',src,{stdout});
});
test('short circuits skip runtime failures but parse all branches',()=>{
 execute('skip-runtime',`print 0 && 1/0,1 || ('x'+1),0 // ('x'+1);`,{stdout:'010'});
 execute('chosen-runtime',`print 1 && 1/0;`,{code:33,message:'Illegal division by zero'});
 execute('parse-skipped',`print 'never';my $x=1?7:;`,{code:22,message:'Z80 syntax error',compileError:true});
});
test('scalar lvalues are resolved before parsing rhs declarations',()=>{
 const source='$x=2;my $r=($x+=(my $x=3));print $r,":",$x;';
 execute('binding-before-rhs',source,{stdout:'5:3'});comparePerl('binding-before-rhs',source,'5:3');
});
test('unsupported lvalues and numeric coercions fail explicitly',()=>{
 for(const source of ['1=2;','(1?$a:$b)=3;','++(1+2);'])
  execute('non-scalar-lvalue',source,{code:23,message:'Z80 unsupported assignment target',compileError:true});
 for(const source of ["print '1'==1;","my $x='a';print $x++;",'print 1 . 2+3;'])
  execute('no-pv-numeric-coercion',source,{code:5,message:'Z80 numeric type error'});
});
test('Z80 table readers decode every original Bison entry including values above 254',()=>{
 const source=fs.readFileSync('build/m20/parser.c','utf8');
 const report=JSON.parse(fs.readFileSync('build/m20/parser-report.json'));
 const expected=[];let body='';
 for(const [name,count] of Object.entries(report.arrays)){
  const start=source.indexOf(name+'[]');const text=source.slice(start).match(/\{([^}]+)\}/)[1];
  const values=text.match(/-?\d+/g).map(Number);assert.equal(values.length,count);
  for(const v of values)expected.push(v&255,(v>>8)&255);
  body+=` LD HL,0
 LD BC,${count}
probe_${name}:
 PUSH BC
 PUSH HL
 CALL m14_read_${name}
 LD A,L
 OUT (PORT_STDOUT),A
 LD A,H
 OUT (PORT_STDOUT),A
 POP HL
 POP BC
 INC HL
 DEC BC
 LD A,B
 OR C
 JP NZ,probe_${name}
`;
 }
 const base=fs.readFileSync('runtime/m20.asm','utf8').replace('JP m2_boot','JP table_probe').replace('ENTRY m2_boot','ENTRY table_probe');
 const asm=base+`
ORG 0x6000
table_probe:
 LD SP,CPU_STACK_TOP
${body}
 XOR A
 JP machine_exit
`;
 const program=assembleSource(asm,'runtime/m20-table-probe.asm');
 const result=runSource('',{image:program,maxTstates:20000000});
 assert.equal(result.fault,null);assert.equal(result.exitCode,0);
 assert.deepEqual(result.stdout,Buffer.from(expected));
 observations.push({name:'Z80 parser table decode',entries:expected.length/2,tstates:result.state.tstates});
});
test('branch traces show only selected operands and all OP boundaries have valid owners',()=>{
 const source='my $x=0;my $y=(0&&++$x)||((1?"a"."b":"unused")//"other");print $y,":",$x;';
 const session=new ExecutionSession({stage:'M20',symbols:abi,origin:image.origin,entry:image.entry},image.binary,source);
 const finish=()=>{while(session.status==='running')session.advance();return session.snapshot();};
 session.start('compile');let snapshot=finish();const samples=[];
 while(!session.machine.done){session.start('op');snapshot=finish();ownershipInvariant(snapshot,snapshot.valueStack);samples.push({op:snapshot.currentOp,stack:snapshot.valueStack});}
 assert.equal(snapshot.status,'normal');assert.equal(snapshot.stdout,'ab:0');
 assert.ok(!snapshot.trace.some(t=>snapshot.ops[t.id-1].kind===abi.OP_INC));
 assert.ok(snapshot.ops.some(op=>op.kind===abi.OP_AND&&op.alternateNext));
 observations.push({name:'short-circuit-steps',source,samples,ops:snapshot.ops,trace:snapshot.trace});
});
test('compound and conditional strings reclaim intermediate ownership in loops',()=>{
 let previous;
 for(const n of [1,10,100,1000]){
  const {o}=execute('expression-plateau-'+n,`my $i=0;while($i<${n}){my $x="a";my $y=(undef//$x)."b";$x.=$y;my $ok=($x eq "aab")&&(++$i>0);}`,{traceLimit:0,maxTstates:300_000_000});
  const metrics={heap:o.heap.highWater,pool:o.pool.highWater,value:o.valueHighWaterBytes};
  if(previous)assert.deepEqual(metrics,previous);previous=metrics;
  assert.equal(o.heap.used,0);assert.equal(o.pool.live,1);
 }
});
after(()=>save('general-expressions'));
