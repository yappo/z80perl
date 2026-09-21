import test,{after} from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {assembleFile,inspectResult,runSource} from '../../build/m4/tools.mjs';
import {execute,comparePerl,save,abi,word,image} from './helpers.mjs';
const valid=[
 ['true-if',"if(1){print 'T'} print 'Z';",'TZ'],
 ['false-no-else',"if(0){print 'T'} print 'Z';",'Z'],
 ['else',"if(0){print 'T'}else{print 'F'}",'F'],
 ['first-true',"if(1){print 'A'}elsif(1){print 'B'}else{print 'C'}",'A'],
 ['second-true',"if(0){print 'A'}elsif(1){print 'B'}elsif(1){print 'C'}else{print 'D'}",'B'],
 ['last-elsif',"if(0){}elsif(0){}elsif(1){print 'C'}",'C'],
 ['all-false',"if(0){}elsif(0){}elsif(0){} print 'Z';",'Z'],
 ['all-false-else',"if(0){}elsif(0){}else{print 'E'}",'E'],
 ['nested',"if(1){if(0){print 'X'}elsif(1){if(0){}else{print 'N'}}} print 'Z'",'NZ'],
 ['empty-blocks',";if(1){}else{};if(0){}elsif(0){} print 'ok'",'ok'],
 ['semicolon-close',"my $n; if(1){$n=2} if($n==2){$n++} print $n",'3'],
 ['comments',"# c\r\nif # c\r\n(1) # c\r\n{print 'T' # c\r\n} # c\r\nelsif(1){} else{}",'T'],
 ['lexical-shadow','$x=10; if(1){my $x=$x+1; print $x,"\\n";} print $x,"\\n";','11\n10\n'],
 ['outer-update','my $x=1; if(1){$x=4; my $y=2; if(1){$x++;}} print $x;','5'],
 ['global-persistence','if(1){$x=3;} print $x,"\\n";','3\n'],
 ['global-fallback','if(1){my $x=7;} print "[",$x,"]\\n"; $x=9; print $x,"\\n";','[]\n9\n'],
 ['global-read-before-write','print $x; $x=7; print $x,"\\n";','7\n'],
 ['global-update-undef','$x++; $y--; print $x,",",$y,"\\n";','1,-1\n'],
 ['global-vs-pad','$x=2; if(1){my $x; $x++; print $x;} print $x;','12'],
 ['redeclare-in-block','my $n=2; if(1){my $n=$n+$n; my $n=$n+$n; print $n;} print $n;','82'],
 ['sibling-scopes','my $n=2; if(0){my $n=7;}elsif($n==2){my $n=$n+1;print $n;}else{my $n=9;} print $n;','32'],
 ['branch-private-name','if(0){my $x=1;}elsif($x){print 9;}else{print 2;} print "[",$x,"]";','2[]'],
 ['later-declaration','if(1){print "[",$x,"]";my $x=7;print $x;}print "[",$x,"]";','[]7[]'],
 ['skip-side-effects','$x=2;if(0){$x=99;$y++;print 9;}else{$x++;}print $x,"[",$y,"]";','3[]'],
 ['else-if-as-nested',"if(0){}else{if(1){print 'A'}}",'A'],
 ['uninitialized-compare','my $x;if($x==0){print "zero";}print "[",$x,"]";','zero[]'],
 ['negative-signed-condition',"if(-1){print 'A'}if(+1){print 'B'}if(-0){print 'X'}",'AB'],
];
for(const [name,raw,stdout] of valid)test(name,()=>{const source=raw;const {o}=execute(name,source,{stdout});comparePerl(name,source,stdout);assert.equal(o.scopeBytes,0);for(const p of o.pads.filter(p=>p.scope!==0))assert.equal(p.value.tag,0);});
for(const [name,expr,truth] of [['undef','$unset',false],['int-zero','0',false],['int-negative','-3',true],['empty',"''",false],['string-zero',"'0'",false],['string-zeros',"'00'",true],['string-decimal',"'0.0'",true],['string-negative-zero',"'-0'",true]])test('truth '+name,()=>{
 const source=`if(${expr}){print 'T'}else{print 'F'}`;execute(name,source,{stdout:truth?'T':'F'});comparePerl(name,source,truth?'T':'F');
});
test('string and undef conditions preserve original SVs',()=>{
 const {o}=execute('truth-preserves',"my $x='0'; my $y; if($x){} if($y){} print $x;",{stdout:'0'});
 assert.equal(o.pads[0].value.tag,2);assert.deepEqual(o.pads[0].value.bytes,[48]);assert.equal(o.pads[1].value.tag,0);
});
test('unselected branches and later conditions do not cause runtime errors',()=>{
 execute('skip-errors',"my $s='abc';if(1){print 'ok'}elsif($s<0){print 1/0;}else{$s++;}if(0){print '12'+1;} ",{stdout:'ok'});
 execute('skip-whole-nest',"if(0){my $s='abc';if($s==0){print 1/0;}}print 'ok'",{stdout:'ok'});
});
test('selected comparison rejects PV and selected arithmetic still diagnoses',()=>{
 execute('compare-type',"my $x='0';\nif($x==0){print 'bad'}",{code:5,message:'Z80 numeric type error',line:2});
 execute('elsif-type',"my $x='0';if(0){}\nelsif($x<0){}",{code:5,message:'Z80 numeric type error',line:2});
 execute('branch-divzero',"if(1){\nprint 'before';\nmy $n=1/0;}",{stdout:'before',code:33,message:'Illegal division by zero',line:3});
});
const invalid=[
 ['missing-condition','if(){}'],['missing-parens','if 1 {}'],['no-block','if(1) print 1;'],
 ['bare-block','{print 1;}'],['modifier','print 1 if(1);'],['else-alone','else{}'],['elsif-alone','elsif(1){}'],
 ['double-else','if(1){}else{}else{}'],['elsif-after-else','if(1){}else{}elsif(1){}'],
 ['else-if','if(1){}else if(1){}'],['semicolon-before-else','if(1){};else{}'],
 ['missing-close','if(1){print 1;'],['extra-close','if(1){}}'],
 ['condition-arithmetic','if($x+1){}'],['condition-assign','if($x=1){}'],['condition-inc','if($x++){}'],
 ['condition-my','if(my $x=1){}'],['condition-vars','if($x==$y){}'],['constant-comparison','if(1==1){}'],
 ['reverse-comparison','if(1<$x){}'],['compare-chain','if($x<1<2){}'],['comparison-expression','print $x<1;'],
 ['condition-string-rhs',"if($x=='1'){}"],['nested-condition-parens','if(($x)){}'],
];
for(const [name,source] of invalid)test('syntax rejection '+name,()=>execute(name,"print 'not executed';\n"+source,{code:22,message:'Z80 syntax error',line:2,compileError:true}));
test('dead branches still receive syntax, subset, binding and ASCII checks',()=>{
 for(const [source,code,message] of [
  ['if(0){my $x=;}',22,'syntax error'],['if(0){print $x+$y;}',34,'different variables in arithmetic'],
  ['if(0){my $_;}',23,'unsupported syntax'],["if(0){print '日本語';}",21,'lexical error'],
  ['if(0){while(1){}}',23,'unsupported syntax'],["if(0){die 'hello';}",23,'unsupported syntax'],
  ["if(0){warn 'later';}",23,'unsupported syntax']])execute(source,source,{code,message:'Z80 '+message,compileError:true});
});
test('longest comparison tokens and source positions are preserved',()=>{
 const source='my $x=1;\nif($x<=-1){}elsif($x!=+1){}else{}';
 const {o}=execute('operator-tokens',source);
 assert.deepEqual(o.tokens.filter(t=>[abi.TOK_LE,abi.TOK_NE].includes(t.kind)).map(t=>[t.lexeme,t.line]),[['<=',2],['!=',2]]);
 assert.ok(o.tokens.some(t=>t.kind===abi.TOK_ELSIF&&t.lexeme==='elsif'));
});
test('M1/M2/M3 preserved executable images remain identical after shared code extraction',()=>{
 for(const stage of ['m2','m3'])assert.deepEqual(Buffer.from(assembleFile(`runtime/${stage}.asm`).binary),fs.readFileSync(`docs/development/results/${stage}/interpreter.bin`));
 const old=assembleFile('runtime/m1.asm'), end=old.symbols.find(s=>s.name.toUpperCase()==='RUNTIME_END').value;
 assert.deepEqual(Buffer.from(old.binary.slice(0x100,end)),fs.readFileSync('docs/development/results/m1/hello.bin').subarray(0x100,end));
});
test('M3 successful scalar programs also execute under the M4 compiler',()=>{
 const cases=JSON.parse(fs.readFileSync('docs/development/results/m3/frontend-observations.json')).filter(r=>r.kind!=='Perl 5.44.0 comparison'&&r.code===0);
 // Extreme M3 parser/capacity measurements have their own stage-specific tests.
 for(const c of cases.filter(c=>!['op512','constants256'].includes(c.name)))execute('m3-'+c.name,c.source,{stdout:c.stdout});
});
test('nested blocks fit to a measured limit and reject overflow before execution',()=>{
 const nested=n=>'if(1){'.repeat(n)+"print 'deep'"+'}'.repeat(n);
 const {o}=execute('nest-17',nested(17),{stdout:'deep'});
 assert.equal(o.parserHighWaterBytes,1968);assert.equal(o.scopeHighWaterBytes,34);
 const {r}=execute('nest-18',nested(18),{code:27,message:'Z80 parser stack capacity error',compileError:true});
 assert.equal(r.memory[abi.VALUE_BASE],0xa5);
});
test('branch-generated OP capacity is checked before any execution',()=>{
 const full='if(0){}'.repeat(102)+"print '';";
 const {o}=execute('op512-branches',full);assert.equal(o.opCount,512);
 execute('op513-branches',full+'$n++;',{code:26,message:'Z80 OP capacity error',compileError:true});
});
test('demo exercises branches, scope and globals',()=>execute('demo',fs.readFileSync('examples/m4/branches.pl'),{stdout:'negative, inner=11\nouter=10, n=7\nstring 00 is true\n'}));
after(()=>save('branches'));
