import test,{after} from 'node:test';
import {execute,save} from './helpers.mjs';
const wrap=n=>Number(BigInt.asIntN(16,n));
// Test oracle uses arbitrary precision independently of the Z80 algorithms.
// No host oracle code is loaded by the runtime or browser.
const edges=[-32768,-32767,-257,-256,-1,0,1,2,255,256,32766,32767];
for(const op of ['+','-','*','/'])test('signed arithmetic boundary matrix '+op,()=>{
 for(const a of edges){
  const bs=edges.filter(b=>op!=='/'||b!==0);
  const expressions=bs.map(b=>`${a} ${op} ${b}`);
  const expected=bs.map(b=>String(wrap(op==='+'?BigInt(a)+BigInt(b):op==='-'?BigInt(a)-BigInt(b):op==='*'?BigInt(a)*BigInt(b):BigInt(a)/BigInt(b))));
  execute(`matrix-${op}-${a}`,'print '+expressions.join(',",",')+';',{stdout:expected.join(',')});
 }
});
test('deterministic operand sample exercises all multiplication/division bits',()=>{
 let state=0x12345678; const next=()=>{state=(Math.imul(state,1664525)+1013904223)>>>0;return (state<<16)>>16;};
 for(let batch=0;batch<12;batch++){
  const expressions=[],expected=[];
  for(let i=0;i<12;i++){const a=next(),b=next()||1,op=i%2?'*':'/';expressions.push(`${a} ${op} ${b}`);expected.push(String(wrap(op==='*'?BigInt(a)*BigInt(b):BigInt(a)/BigInt(b))));}
  execute('random-'+batch,'print '+expressions.join(',",",')+';',{stdout:expected.join(',')});
 }
});
test('very large decimal literal folds each digit without host number conversion',()=>{
 const digits='9876543210123456789'.repeat(100);execute('huge-literal','print '+digits+';',{stdout:String(wrap(BigInt(digits)))});
});
after(()=>save('arithmetic'));
