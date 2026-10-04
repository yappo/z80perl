import test from 'node:test';
import assert from 'node:assert/strict';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
import {compile} from '../bank-compiler/compile-fixture.mjs';
const wrap=n=>Number(BigInt.asUintN(16,BigInt(n)));
const signed=n=>Number(BigInt.asIntN(16,BigInt(n)));
const word=n=>[n&255,n>>>8&255];
const values=[-32768,-32767,-256,-3,-1,0,1,3,255,32767];
for(const op of [7,8,9,10,11,12])test(`shared Z80 integer operation ${op} preserves signed boundaries and wrapping`,()=>{
 const cases=[];
 for(const left of values)for(const right of op<11?values:[0]){
  const error=op===10&&right===0?14:0;
  const result=error?0:wrap(op===7?left+right:op===8?left-right:op===9?left*right:op===10?BigInt(left)/BigInt(right):op===11?left:-left);
  cases.push({left,right,error,result});
 }
 const bytes=cases.flatMap(({left,right,result,error})=>[...word(wrap(left)),...word(wrap(right)),...word(result),error]);
 const f=kernelFixture(`LD IY,inputs\nLD BC,${cases.length}
next:\nPUSH BC\nLD L,(IY+0)\nLD H,(IY+1)\nLD E,(IY+2)\nLD D,(IY+3)\nLD A,${op}\nCALL iv32_arithmetic\nOUT (0xF0),A\nJR C,skip_value\nLD A,L\nOUT (0xF0),A\nLD A,H\nOUT (0xF0),A
skip_value:\nLD DE,7\nADD IY,DE\nPOP BC\nDEC BC\nLD A,B\nOR C\nJR NZ,next\nXOR A\nOUT (0xF2),A\nHALT
inputs:\nDB ${bytes.join(',')}`,{maxTstates:2_000_000});
 f.machine.run();assert.equal(f.machine.exitCode,0);assert.deepEqual(f.machine.stdout,cases.flatMap(c=>c.error?[c.error]:[0,...word(c.result)]));
});
for(const [left,op,right] of [[32767,'+',1],[-32768,'-',1],[32767,'*',255],[-32768,'/',-1],[-5,'/',3],[5,'/',-3],[-5,'/',-3],[3,'/',5]])test(`folded and dynamic IV arithmetic agree for ${left}${op}${right}`,()=>{
 const operator={'+':(a,b)=>a+b,'-':(a,b)=>a-b,'*':(a,b)=>a*b,'/':(a,b)=>a/b}[op];
 const expected=String(signed(operator(BigInt(left),BigInt(right))));
 const result=compile(`my $folded=(${left})${op}(${right});print $folded,":";my $a=${left};my $b=${right};print $a${op}$b;`);
 assert.equal(result.compileError,0);assert.equal(result.runtimeError,0);assert.equal(result.output,expected+':'+expected);
});
