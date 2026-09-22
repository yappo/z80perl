import test,{after} from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {execute,comparePerl,save} from './helpers.mjs';
const cases=[
 ['zero',"while(0){print 'X';$unused++;}print 'done';",'done'],
 ['one','my $n=1;while($n){print $n;$n--;}print $n;','10'],
 ['increment','my $n=0;while($n<3){print $n;$n++;}print $n;','0123'],
 ['decrement','my $n=2;while($n>=-1){print $n,",";--$n;}print $n;','2,1,0,-1,-2'],
 ['not-equal','my $n=-2;while($n!=1){++$n;print $n,",";}','-1,0,1,'],
 ['equal','my $n;while($n==0){$n++;}print $n;','1'],
 ['less-equal','my $n=0;while($n<=2){$n++;}print $n;','3'],
 ['greater','my $n=3;while($n>0){$n--;}print $n;','0'],
 ['fresh-undef','my $i=0;while($i<3){my $x;print "[",$x,"]";$x++;print $x;$i++;}','[]1[]1[]1'],
 ['fresh-initializer','my $i=0;while($i<3){my $x=7;$x++;print $x;$i++;}','888'],
 ['global-persists','while($g<3){my $n;$g++;$n++;print $g,$n;}print $g;','1121313'],
 ['shadow-global','$x=10;my $i=0;while($i<2){my $x=$x+1;print $x,",";$i++;}print $x;','11,11,10'],
 ['shadow-lexical','my $x=10;my $i=0;while($i<2){my $x=$x+1;print $x,",";$i++;}print $x;','11,11,10'],
 ['condition-binding','my $n=2;while($n){$n--;my $n=$n+10;print $n,",";}print $n;','11,10,0'],
 ['branch-in-loop',"my $n=0;while($n<3){if($n==0){print 'A'}elsif($n==1){print 'B'}else{print 'C'}$n++;}",'ABC'],
 ['loop-in-branch',"my $n=2;if($n){while($n){print $n;$n--;}}elsif(1){print 'X'}print 'Z';",'21Z'],
 ['loop-in-else',"if(0){print 'X'}else{my $n=0;while($n<2){print $n;$n++;}}print 'Z';",'01Z'],
 ['loop-in-elsif',"if(0){}elsif(1){my $n=2;while($n){print $n;$n--;}}else{}",'21'],
 ['nested-loops','my $i=0;while($i<2){my $j=0;while($j<3){print $i,$j,",";$j++;}$i++;}','00,01,02,10,11,12,'],
 ['successive-loops','my $i=0;while($i<2){$i++;}while($i>0){print $i;$i--;}print $i;','210'],
 ['nested-same-name','my $i=0;while($i<2){$i++;my $i=2;while($i){print $i;$i--;}}print $i;','21212'],
 ['conditional-declaration','my $i=0;while($i<3){if($i!=1){my $x;print "[",$x,"]";$x=8;}$i++;}print "[",$x,"]";','[][][]'],
 ['undef-condition',"while($unset){print 'X'}print '[',$unset,']';",'[]'],
 ['empty-string',"while(''){print 'X'}print 'ok';",'ok'],
 ['zero-string',"while('0'){print 'X'}print 'ok';",'ok'],
 ['mutable-string-truth',"my $s='00';while($s){print $s;$s='0';}print $s;",'000'],
 ['copy-survives-leave',"my $i=0;while($i<2){my $s='copy';$saved=$s;$i++;}print $saved;",'copy'],
 ['comments-and-close','my $n=1;while # c\n($n) # c\n{print $n;$n-- # c\n}print $n','10'],
 ['keyword-names','my $while=1;while($while){$while--;}print $while;','0'],
 ['empty-false-body','while(0){}print 1;','1'],
 ['skip-loop-errors',"if(0){while(1){print 1/0;}}while(0){print 'x'+1;}print 'ok';",'ok'],
];
for(const [name,source,stdout] of cases)test(name,()=>{execute(name,source,{stdout});comparePerl(name,source,stdout);});
test('condition reads changed type on every iteration',()=>{
 execute('second-condition-type',"my $n=0;\nwhile($n<2){print $n;$n='1';}",{stdout:'0',code:5,message:'Z80 numeric type error',line:2});
});
test('runtime arithmetic error stops the loop and following statements',()=>{
 const source="my $n=2;\nwhile($n){\nprint $n;\nmy $x=1/0;\n$n--;\n}print 'after';";
 execute('loop-divzero',source,{stdout:'2',code:33,message:'Illegal division by zero',line:4});
 comparePerl('loop-divzero',source,'2',{integer:true,abnormal:true,stderr:'Illegal division by zero at case.pl line 4.\n'});
});
const rejected=[
 'while(){}','while 1 {}','while(1) print 1;','while($x+1){}','while($x=$x){}',
 'while($x++){}','while(my $x=1){}','while($x<$y){}','while(1<2){}','while(($x)){}',
 'while(0){}else{}','while(0){}elsif(1){}','print 1 while(0);',
];
for(const source of rejected)test('reject '+source,()=>execute(source,"print 'before';\n"+source,{compileError:true,code:22,message:'Z80 syntax error',line:2}));
test('future syntax stays rejected even inside a never executed loop',()=>{
 for(const statement of ['last;','next;','redo;','continue {}',"warn 'x';","die 'hello';"])
 execute(statement,'while(0){'+statement+'}',{compileError:true,code:23,message:'Z80 unsupported syntax'});
 execute('two-vars','while(0){print $x+$y;}',{compileError:true,code:34,message:'Z80 different variables in arithmetic'});
});
test('16-bit wrap changes the next condition without an arithmetic trap',()=>{
 execute('increment-wrap','my $n=32767;while($n>0){print $n;$n++;}print ",",$n;',{stdout:'32767,-32768'});
 execute('decrement-wrap','my $n=-32768;while($n<0){print $n;$n--;}print ",",$n;',{stdout:'-32768,32767'});
});
test('M4 successful sources also run through M5',()=>{
 const cases=JSON.parse(fs.readFileSync('docs/development/results/m4/branches-observations.json'));
 for(const c of cases.filter(c=>c.code===0))execute('m4-'+c.name,c.source,{stdout:c.stdout});
});
test('demo',()=>{const source=fs.readFileSync('examples/m5/loops.pl','utf8'),stdout='n=0, fresh=[], zero\nn=1, fresh=[], one\nn=2, fresh=[], two\ntotal=3, n=3\n';execute('demo',source,{stdout});comparePerl('demo',source,stdout);});
after(()=>save('loops'));
