import test,{after} from 'node:test';
import {execute,comparePerl,save} from './helpers.mjs';
const edges=[-32768,-32767,-257,-1,0,1,2,127,255,256,32766,32767];
const compare={'==':(a,b)=>a===b,'!=':(a,b)=>a!==b,'<':(a,b)=>a<b,'<=':(a,b)=>a<=b,'>':(a,b)=>a>b,'>=':(a,b)=>a>=b};
for(const [op,predicate] of Object.entries(compare))test('signed comparison matrix '+op,()=>{
 for(const a of edges){
  const source=`my $n=${a};`+edges.map(b=>`if($n${op}${b}){print '1'}else{print '0'}`).join('');
  const stdout=edges.map(b=>predicate(a,b)?'1':'0').join('');
  execute(`matrix-${op}-${a}`,source,{stdout});comparePerl(`matrix-${op}-${a}`,source,stdout);
 }
});
test('wrapped signed literals in conditions follow the 16-bit contract',()=>{
 for(const [condition,expected] of [['65536',false],['65535',true],['-65536',false],['+65537',true]])execute('wrap-'+condition,`if(${condition}){print 'T'}else{print 'F'}`,{stdout:expected?'T':'F'});
 execute('wrapped-comparison','my $n=-1;if($n==65535){print 1}if($n < -32769){print 2}',{stdout:'12'});
});
after(()=>save('comparison'));
