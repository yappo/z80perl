import test,{after} from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {execute,comparePerl,save,abi,observations} from './helpers.mjs';
for(const c of JSON.parse(fs.readFileSync('tests/m10/reference-cases.json')))test(c.name,()=>{
 execute(c.name,c.source,c);comparePerl(c.name,c.source,c.stdout,c);
});
const wrap=n=>Number(BigInt.asIntN(16,n));
const edges=[-32768,-32767,-257,-256,-1,0,1,2,255,256,32766,32767];
const arithmetic={'+':(a,b)=>a+b,'-':(a,b)=>a-b,'*':(a,b)=>a*b,'/':(a,b)=>a/b};
for(const [op,calculate] of Object.entries(arithmetic))test('independent signed16 variable matrix '+op,()=>{
 for(const a of edges){
  const bs=edges.filter(b=>op!=='/'||b!==0);
  const source=`my $a=${a};my $b;`+bs.map(b=>`$b=${b};print $a${op}$b,",";`).join('');
  execute(`matrix-${op}-${a}`,source,{stdout:bs.map(b=>wrap(calculate(BigInt(a),BigInt(b)))+',').join('')});
 }
});
const comparisons={'==':(a,b)=>a===b,'!=':(a,b)=>a!==b,'<':(a,b)=>a<b,'<=':(a,b)=>a<=b,'>':(a,b)=>a>b,'>=':(a,b)=>a>=b};
for(const [op,compare] of Object.entries(comparisons))test('signed comparison of expression results '+op,()=>{
 for(const a of [-32768,-1,0,1,32767]){
  const bs=[-32768,-1,0,1,32767];
  const source=`my $a=${a};my $b;`+bs.map(b=>`$b=${b};if($a+1 ${op} $b-1){print 1;}else{print 0;}`).join('');
  execute(`compare-${op}-${a}`,source,{stdout:bs.map(b=>+compare(wrap(BigInt(a)+1n),wrap(BigInt(b)-1n))).join('')});
 }
});
test('intermediate wrap, literal wrap and truncating division survive nested variables',()=>{
 for(const [source,stdout] of [
  ['my $a=32767;my $b=1;my $c=2;print +($a+$b)/$c;','-16384'],
  ['my $a=-32768;my $b=-1;print $a/$b;','-32768'],
  ['my $a=300;my $b=300;my $c=2;print $a*$b/$c;','12232'],
  ['my $a=65536;my $b=65537;if($a+$b == 1){print 1;}','1'],
  ['my $a=2;my $b=3;print -($a+$b)*-($b-1);','10'],
 ])execute('wrap',source,{stdout});
});
test('undef reads, shadowed bindings and output do not mutate operand SVs',()=>{
 const source='my $u;print $u+$missing,":";if(($u+$missing)==0){print "ok";}print "[",$u,$missing,"]";';
 const {o}=execute('undef-operands',source,{stdout:'0:ok[]'});
 assert.equal(o.pads[0].value.tag,0);assert.equal(o.globals[0].materialized,false);
 const shadow='my $a=2;my $b=3;if($a<$b){my $a=$a+$b;my $b=$a+$b;print $a+$b,":";}print $a+$b;';
 execute('different-scope-bindings',shadow,{stdout:'13:5'});comparePerl('different-scope-bindings',shadow,'13:5');
});
for(const [expression,truth] of [["''",false],["'0'",false],["'00'",true],["'0.0'",true],['$u',false],['-$u',false],['1-1',false],['-1+0',true]])test('bare parenthesized expression truth '+expression,()=>{
 const source=`if(((${expression}))){print 'T';}else{print 'F';}`;
 execute('truth-'+expression,source,{stdout:truth?'T':'F'});comparePerl('truth-'+expression,source,truth?'T':'F');
});
test('selected arithmetic and comparison diagnose, skipped paths do not execute',()=>{
 for(const expr of ["$a+'1'","'1'+$a","$a<'1'","'1'<$a","$a<('1'+1)"])
  execute('condition-type',`my $a=1;\nif(${expr}){print 'bad';}`,{code:5,message:'Z80 numeric type error',line:2});
 for(const keyword of ['if','while'])execute('condition-zero',`my $a=1;my $b=2;\n${keyword}($a/($b-$b)<1){}`,{code:33,message:'Illegal division by zero',line:2});
 execute('skip-runtime-errors',"my $a=1;my $b=2;if($a<$b){print 'ok';}elsif($a/(1-1)){}else{print $a+'x';}while($a-$a){if('x'<$b){}}",{stdout:'ok'});
});
test('operand subtrees execute left to right before their parent',()=>{
 const {o}=execute('tree-order','my $a=2;my $b=3;my $c=4;print +($a+$b)*($b-$c);',{stdout:'-5'});
 const root=o.ops.find(p=>p.kind===abi.OP_PRINT);
 const postorder=id=>{const op=o.ops[id-1],out=[];for(let c=op.child;c;c=o.ops[c-1].sibling)out.push(...postorder(c));return [...out,id];};
 const expected=postorder(root.id);
 assert.deepEqual(o.trace.slice(o.trace.findIndex(t=>t.id===root.id)-expected.length+1,o.trace.findIndex(t=>t.id===root.id)+1).map(t=>t.id),expected);
 assert.deepEqual(expected.map(id=>o.ops[id-1].kind),[abi.OP_PADSV,abi.OP_PADSV,abi.OP_ADD,abi.OP_POSITIVE,abi.OP_PADSV,abi.OP_PADSV,abi.OP_SUBTRACT,abi.OP_MULTIPLY,abi.OP_PRINT]);
 assert.equal(o.valueHighWaterBytes,6);assert.equal(o.pool.highWater,5);
 observations.push({name:'tree-order',ops:o.ops,trace:o.trace});
 // A left-subtree error must happen before the right subtree is evaluated.
 execute('left-error-first',"my $a=1;my $z=0;print +($a/$z)+('x'+$a);",{code:33,message:'Illegal division by zero'});
 execute('reverse-error-first',"my $a=1;my $z=0;print +('x'+$a)+($a/$z);",{code:5,message:'Z80 numeric type error'});
});
test('loop condition rereads both variables and evaluates after each body',()=>{
 const source='my $i=0;my $limit=7;while($i+1<$limit-1){print $i;$i++;$limit--;}print ":",$i,",",$limit;';
 const {o}=execute('reevaluate',source,{stdout:'012:3,4'});comparePerl('reevaluate',source,'012:3,4');
 const count=kind=>o.trace.filter(t=>o.ops[t.id-1].kind===kind).length;
 assert.equal(count(abi.OP_LT),4);assert.equal(count(abi.OP_ADD),4);assert.equal(count(abi.OP_SUBTRACT),4);
 const source2='my $a=1;my $b=2;while($a<$b){$b="2";}';
 execute('recheck-type',source2,{code:5,message:'Z80 numeric type error'});
});
const rejected=[
 'my $a=$x<$y;','print $x<$y;','if($a<$b<$c){}','if($a==$b==$c){}',
 'if(($a<$b)){}','if($a&&$b){}','if($a||$b){}','if(!$a){}',
 'if($a=1){}','while($a++){}','if(++$a){}','if(my $a=1){}',
 '$a+=$b;','print $a++;','sub f {}',
];
for(const source of rejected)test('outside M10 '+source,()=>{
 const {o}=execute('reject',"print 'unreachable';\n"+source,{code:source.includes('&&')||source.includes('||')?21:(source.startsWith('sub')||source.includes('!'))?23:22,
  message:source.includes('&&')||source.includes('||')?'Z80 lexical error':(source.startsWith('sub')||source.includes('!'))?'Z80 unsupported syntax':'Z80 syntax error',line:2,compileError:true});
 assert.equal(o.traceCount,0);
});
test('Fibonacci uses multiple values with fresh lexical temporaries',()=>{
 const source=fs.readFileSync('examples/m10/fibonacci.pl','utf8'),stdout='0\n1\n1\n2\n3\n5\n8\n13\n21\n34\n';
 const {o}=execute('fibonacci',source,{stdout});comparePerl('fibonacci',source,stdout);
 assert.equal(o.pads.find(p=>p.name==='$next').value.tag,0);
});
after(()=>save('expressions'));
