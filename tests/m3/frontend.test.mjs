import test,{after} from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {execute,comparePerl,save,abi,word} from './helpers.mjs';
const cases=[
 ['empty',';# nothing',''],
 ['undef-read','my $x; print "[",$x,"]",$x+2,":",$x;','[]2:'],
 ['global-read','print "[",$missing,"]";','[]'],
 ['global-inc-dec','$x++; --$y; print $x,",",$y;','1,-1'],
 ['global-write','$x=5; $x++; print $x;','6'],
 ['same-name-my','$x=3; my $x=$x+$x; print $x; my $x=$x+1; print $x;','67'],
 ['fresh-my','my $x=3; my $x; print "[",$x,"]";','[]'],
 ['copy-and-update','my $x=7; my $y=$x; $x++; $y--; print $x,",",$y;','8,6'],
 ['type-reassignment',"my $x='abc'; my $y=$x; $x=8; my $z=$x; $x='def'; print $y,',',$z,',',$x;",'abc,8,def'],
 ['undef-copy','my $x; my $y=$x; $x++; print $x,"[",$y,"]";','1[]'],
 ['undef-decrement','my $x; --$x; print $x;','-1'],
 ['all-updates','my $x=8; $x++; ++$x; $x--; --$x; print $x;','8'],
 ['same-var-arithmetic','my $n=3; print $n*($n+1),",",$n+$n;','12,6'],
 ['rhs-other-target','my $x=2; $y=$x+$x; print $y;','4'],
 ['different-output-args','my $x=2; my $y=3; print $x+1,",",$y*2;','3,6'],
 ['precedence','print 2+3*4,",",20-6-3,",",+ (2+3)*4;','14,11,20'],
 ['division-associativity','print 24/3/2,",",24/(3/2);','4,24'],
 ['signs','print - -5,",",- +5,",",+ -5,",",2*-3;','5,-5,-5,-6'],
 ['keyword-names','my $print=4; my $if=3; $_=2; print $print,$if,$_;','432'],
 ['case-and-prefix','$a=1; $A=2; $aa=3; $_a0=4; print $a,$A,$aa,$_a0;','1234'],
 ['string-regression',String.raw`print 'a\nb',"\n",'\'',"\$\@";`,"a\\nb\n'$@"],
 ['comments-crlf', '# one\r\nmy $n=2; # two\r\nprint $n+3 # last','5'],
 ['print-does-not-coerce','my $x=12; print $x; $x++; print ",",$x;','12,13'],
 ['my-rhs-undef','my $n=$n+1; print $n;','1'],
 ['multiline-statement','my $n=\n2+3;\nprint $n;', '5'],
];
for(const [name,source,stdout] of cases)test(name,()=>{
 const {o}=execute(name,source,{stdout});comparePerl(name,source,stdout,{integer:name==='division-associativity'});
 if(name==='global-read'){assert.equal(o.globals[0].materialized,false);assert.equal(o.globals[0].value.tag,0);}
 if(name==='undef-read')assert.equal(o.pads[0].value.tag,0);
 if(name==='same-name-my'){assert.deepEqual(o.pads.map(p=>p.value.integer),[6,7]);assert.equal(o.globals[0].value.integer,3);}
 if(name==='print-does-not-coerce')assert.equal(o.pads[0].value.tag,1);
});
for(const v of JSON.parse(fs.readFileSync('tests/m0/integer-vectors.json')))test('16-bit contract: '+v.id,()=>{
 execute(v.id,v.source,{stdout:String(v.expected)});
 if(v.id.startsWith('divide_')&&v.id!=='divide_overflow')comparePerl(v.id,v.source,String(v.expected),{integer:true});
});
test('OP tree stores nested children and siblings independently of execution order',()=>{
 const {r,o}=execute('optree','my $n=2+3*4; print $n,1;',{stdout:'141'});
 assert.deepEqual(o.ops.map(p=>[p.id,p.kind,p.next,p.child,p.sibling,p.operand]),[
  [1,1,2,0,4,1],[2,1,3,0,3,2],[3,1,4,0,0,3],[4,9,5,2,0,0],
  [5,7,6,1,0,0],[6,5,7,5,9,257],[7,3,8,0,8,257],[8,1,9,0,0,4],[9,2,0,7,0,2]]);
 assert.equal(o.root,6);assert.equal(o.entry,1);
 assert.deepEqual(o.trace.map(t=>t.id),[1,2,3,4,5,6,7,8,9]);
 const run=r.phases.find(p=>p.phase===2).tstates;
 assert.ok(o.tokens.every(t=>t.tstates<run));assert.ok(o.reductions.every(t=>t.tstates<run));
 assert.equal(o.temporaryHighWater,2);
});
test('binding identity is resolved before introducing the next my',()=>{
 const {o}=execute('binding-ids','$n=2; my $n=$n+$n; my $n=$n+$n; print $n;',{stdout:'8'});
 assert.deepEqual(o.ops.filter(p=>p.kind===abi.OP_GVSV).map(p=>p.operand),[385,385]);
 assert.deepEqual(o.ops.filter(p=>p.kind===abi.OP_PADSV).map(p=>p.operand),[257,257,258]);
});
const rejected=[
 ['different-vars','my $x=1; my $y=1; print $x+$y;',34,'different variables in arithmetic'],
 ['nested-vars','print $x*($y+1);',34,'different variables in arithmetic'],
 ['nested-constant-vars','print (1+$x)+$y;',22,'syntax error'],
 ['different-vars-unary','print +$x + -$y;',34,'different variables in arithmetic'],
 ['increment-expression','print $x++;',22,'syntax error'],
 ['assignment-expression','print $x=1;',22,'syntax error'],
 ['chain-assignment','$x=$y=1;',22,'syntax error'],
 ['compound-assignment','$x+=1;',22,'syntax error'],
 ['no-args','print;',22,'syntax error'],
 ['paren-call','print($x);',22,'syntax error'],
 ['paren-call-spaced','print ($x);',22,'syntax error'],
 ['bare-block',"{ my $x=1; }",23,'unsupported syntax'],
 ['bare-expression','1+2;',22,'syntax error'],
 ['bare-undef','print undef;',23,'unsupported syntax'],
 ['my-underscore','my $_;',23,'unsupported syntax'],
 ['special','$1=2;',23,'unsupported syntax'],
 ['my-list','my ($x,$y);',22,'syntax error'],
 ['numeric-leading-zero','print 012;',23,'unsupported syntax'],
 ['numeric-zero-zero','print 00;',23,'unsupported syntax'],
 ['hex','print 0xff;',23,'unsupported syntax'],
 ['binary','print 0b11;',23,'unsupported syntax'],
 ['float','print 1.5;',23,'unsupported syntax'],
 ['exponent','print 1e3;',23,'unsupported syntax'],
 ['separator','print 1_000;',23,'unsupported syntax'],
 ['number-suffix','print 12abc;',23,'unsupported syntax'],
 ['longest-operator','print --1;',22,'syntax error'],
 ['incomplete-inc','$x+++1;',22,'syntax error'],
 ['comparison','print $x==1;',22,'syntax error'],
 ['semicolon','my $x=1 print $x;',22,'syntax error'],
 ['missing-rhs','my $x=;',22,'syntax error'],
 ['our','our $x;',23,'unsupported syntax'],['local','local $x;',23,'unsupported syntax'],
 ['strict','use strict;',23,'unsupported syntax'],['if','if(1){}',23,'unsupported syntax'],
 ['while','while(1){}',23,'unsupported syntax'],['warn',"warn 'x';",23,'unsupported syntax'],
 ['die',"die 'hello';",23,'unsupported syntax'],
 ['interpolation','print "$x";',23,'unsupported syntax'],
 ['ascii',"print '日本語';",21,'lexical error'],
];
for(const [name,source,code,message] of rejected)test('reject: '+name,()=>{
 execute(name,source,{code,message:'Z80 '+message,compileError:true});
 execute(name+'-after-print',"print 'must not run';\n"+source,{code,message:'Z80 '+message,line:2,compileError:true});
});
const typeErrors=["print '12'+1;", "my $x='12'; $x++;", "my $x=''; --$x;", "print 'x'*0;", "print 1/'2';", "print -'2';", "print +'2';"];
for(const [i,source] of typeErrors.entries())test('runtime type '+i,()=>execute('type-'+i,"print 'before';\n"+source,{stdout:'before',code:5,message:'Z80 numeric type error',line:2}));
test('division by zero uses statement line and agrees with pinned Perl',()=>{
 const source="print 'before';\nmy $x =\n 1 / 0; print 'after';";
 execute('zero-divisor',source,{stdout:'before',code:33,message:'Illegal division by zero',line:2});
 // Perl reports the operator line for this multiline form, whereas our approved
 // compact diagnostics use the statement start. Compare an identical single-line case.
 const same="print 'before';\nmy $x=1/0; print 'after';";
 execute('zero-divisor-single',same,{stdout:'before',code:33,message:'Illegal division by zero',line:2});
 comparePerl('zero-divisor-single',same,'before',{integer:true,abnormal:true,stderr:'Illegal division by zero at case.pl line 2.\n'});
 execute('undef-divisor','my $x; print 1/$x;',{code:33,message:'Illegal division by zero'});
});
test('statements reclaim temporary values without changing copied values',()=>{
 const {r,o}=execute('temp-reclamation','my $n=0;'+ '$n=$n+1;'.repeat(100)+'print $n;',{stdout:'100'});
 assert.equal(o.temporaryHighWater,1);assert.equal(word(r.memory,abi.TEMP_COUNT),0);
 assert.equal(o.pads[0].value.integer,100);assert.ok(o.cpuHighWaterBytes<128);
});
test('source capacity and long names use byte lengths',()=>{
 execute('4096',"print 1;#"+' '.repeat(4087),{stdout:'1'});
 execute('4097',"print 1;#"+' '.repeat(4088),{code:20,message:'Z80 source capacity error',compileError:true});
 const n='n'.repeat(300);execute('long-name',`$${n}=3; print $${n};`,{stdout:'3'});
});
test('pad and global bounds are checked independently',()=>{
 execute('pad128',Array.from({length:128},()=> 'my $x;').join(''));
 execute('pad129',Array.from({length:129},()=> 'my $x;').join(''),{code:29,message:'Z80 pad capacity error',compileError:true});
 execute('global128',Array.from({length:128},(_,i)=>`$n${i}++;`).join(''));
 execute('global129',Array.from({length:129},(_,i)=>`$n${i}++;`).join(''),{code:30,message:'Z80 global capacity error',compileError:true});
});
test('constant, OP and parser limits stop with bounded writes',()=>{
 execute('constants256','print '+Array(256).fill('0').join(','),{stdout:'0'.repeat(256)});
 execute('constants257','print '+Array(257).fill('0').join(','),{code:25,message:'Z80 SV capacity error',compileError:true});
 execute('op512','$n++;'.repeat(512));
 execute('op513','$n++;'.repeat(513),{code:26,message:'Z80 OP capacity error',compileError:true});
 execute('parser-overflow','print +'+ '('.repeat(130)+'1'+')'.repeat(130),{code:27,message:'Z80 parser stack capacity error',compileError:true});
});
test('published demo has fixed output',()=>execute('demo',fs.readFileSync('examples/m3/variables.pl'),{stdout:'unset=[]\nn=11, square=121\nZ80, copy=11, global=1\nwrap=-16384, division=-1\n'}));
after(()=>save('frontend'));
