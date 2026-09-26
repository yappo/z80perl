import test,{after} from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {execute,comparePerl,save,abi} from './helpers.mjs';
const suffix=' at case.pl line 1.\n';
const argumentsCases=[
 ['text',"'hello'",'hello'+suffix],
 ['newline','"hello\\n"','hello\n'],
 ['newline-only','"\\n"','\n'],
 ['embedded-newline','"a\\nb"','a\nb'+suffix],
 ['cr','"a\\r"','a\r'+suffix],
 ['crlf','"a\\r\\n"','a\r\n'],
 ['many',"'a',12,',',-3",'a12,-3'+suffix],
 ['minmax','-32768,",",32767','-32768,32767'+suffix],
 ['zero','0','0'+suffix],
 ['zero-string',"'0'",'0'+suffix],
 ['tail-empty','"x\\n", "", $unset','x\n'],
 ['tail-iv','"x\\n",0','x\n0'+suffix],
 ['prefix-empty',"'', $unset, 'end'",'end'+suffix],
 ['arithmetic','+((2+3)*4),",",-5/3','20,-1'+suffix],
];
for(const op of ['warn','die'])for(const [name,args,stderr] of argumentsCases){
 test(`${op} ${name}`,()=>{
  const source=`print 'before';${op} ${args};print 'after';`,stdout=op==='warn'?'beforeafter':'before';
  const {o}=execute(`${op}-${name}`,source,{stdout,stderr,code:op==='die'?abi.E_DIE:0});
  comparePerl(`${op}-${name}`,source,stdout,{stderr,abnormal:op==='die',integer:name==='arithmetic'});
  const diagnostic=o.ops.find(p=>p.kind===(op==='warn'?abi.OP_WARN:abi.OP_DIE));
  assert.ok(diagnostic);
  if(op==='die')assert.equal(o.trace.at(-1).id,diagnostic.id);
 });
}
for(const op of ['warn','die'])for(const args of ["''",'$unset',"'', $unset, ''"]){
 test(`${op} empty ${args}`,()=>{
  const source=`${op} ${args};print 'ok';`,stdout=op==='warn'?'ok':'',stderr=(op==='warn'?"Warning: something's wrong":'Died')+suffix;
  execute(source,source,{stdout,stderr,code:op==='die'?abi.E_DIE:0});
  comparePerl(source,source,stdout,{stderr,abnormal:op==='die'});
 });
}
const programs=[
 ['warn-then-die',"warn 'first';print 'continued';die 'last';print 'never';",'continued','first'+suffix+'last'+suffix,true],
 ['repeated-warnings','my $n=0;while($n<3){warn $n,"\\n";$n++;}print $n;','3','0\n1\n2\n',false],
 ['choose-branches',"my $n=0;while($n<3){if($n==0){warn 'A'}elsif($n==1){warn 'B'}else{warn 'C'}$n++;}print $n;",'3','A'+suffix+'B'+suffix+'C'+suffix,false],
 ['die-in-nested-loop','my $n=0;while($n<3){$n++;if($n==2){my $x=9;die "stop\\n";}print $n;}print "never";','1','stop\n',true],
 ['skip-die',"if(0){die 'X'}elsif(1){warn 'ok'}else{die 'Y'}while(0){die 'Z'}print 'done';",'done','ok'+suffix,false],
 ['mutable-values',"my $x='text';warn $x; $x=7;warn $x; $x++;print $x;",'8','text'+suffix+'7'+suffix,false],
 ['keyword-names','my $warn=3;my $die=4;warn $warn,$die;print $warn,$die;','34','34'+suffix,false],
 ['multiline','\n# comment\nwarn\n "message",\n 12;\nprint "ok";','ok','message12 at case.pl line 3.\n',false],
 ['crlf-source','\r\nwarn "x";\r\ndie "end";','', 'x at case.pl line 2.\nend at case.pl line 3.\n',true],
 ['line-10','\n'.repeat(9)+"warn 'x';",'','x at case.pl line 10.\n',false],
 ['line-100','\n'.repeat(99)+"die 'x';",'','x at case.pl line 100.\n',true],
 ['line-1000','\n'.repeat(999)+"warn 'x';",'','x at case.pl line 1000.\n',false],
 ['default-reset',"warn 'x';warn '';print 'ok';",'ok','x'+suffix+"Warning: something's wrong"+suffix,false],
 ['warn-keeps-undef','warn $unset;my $n=$unset;print "[",$n,"]";','[]',"Warning: something's wrong"+suffix,false],
 ['same-binding-arithmetic','my $n=3;warn $n+$n;print $n;','3','6'+suffix,false],
];
for(const [name,source,stdout,stderr,abnormal] of programs)test(name,()=>{
 execute(name,source,{stdout,stderr,code:abnormal?abi.E_DIE:0});
 comparePerl(name,source,stdout,{stderr,abnormal});
});
test('all arguments evaluate before any diagnostic text is emitted',()=>{
 for(const op of ['warn','die']){
  const source=`print 'before';\n${op} 'must not appear',1/0;print 'after';`;
  const stderr='Illegal division by zero at case.pl line 2.\n';
  execute(op+'-argument-error',source,{stdout:'before',stderr,code:33});
  comparePerl(op+'-argument-error',source,'before',{stderr,integer:true,abnormal:true});
 }
});
test('diagnostic arguments accept multiple bindings but reject string numeric conversion',()=>{
 execute('two-vars',"warn $x+$y;",{stderr:'0 at case.pl line 1.\n'});
 execute('type-error',"warn 'prefix','1'+1;",{code:5,message:'Z80 numeric type error'});
});
for(const source of ['warn;','die;','warn();','die();',"warn('x');","die ('x');"])
 test('reject '+source,()=>execute(source,"print 'before';\n"+source,{code:22,message:'Z80 syntax error',line:2,compileError:true}));
test('a syntax error after die is still detected before execution',()=>{
 execute('whole-source',"die 'hello';\nmy ;",{code:22,message:'Z80 syntax error',line:2,compileError:true});
});
test('earlier behavior corpus within current OP capacity has the same output',()=>{
 for(const c of JSON.parse(fs.readFileSync('docs/development/results/m5/loops-observations.json')).filter(c=>c.code===0&&!c.name.includes('op512')&&c.name!=='m4-m3-temp-reclamation'))
  execute('m5-'+c.name,c.source,{stdout:c.stdout});
});
test('historical wide print now reaches the explicit OP limit before execution',()=>{
 const c=JSON.parse(fs.readFileSync('docs/development/results/m5/loops-observations.json')).find(c=>c.name==='m4-m3-temp-reclamation');
 execute('historical-wide-print',c.source,{code:26,message:'Z80 OP capacity error',compileError:true});
});
test('demonstration and final semicolon-free die',()=>{
 for(const [name,stdout,stderr,code] of [
  ['diagnostics','start\ncontinued: 3\n','count: 1\nlast iteration at case.pl line 5.\n',0],
  ['finale','','hello'+suffix,abi.E_DIE]]){
  const source=fs.readFileSync(`examples/m6/${name}.pl`,'utf8');
  execute(name,source,{stdout,stderr,code});comparePerl(name,source,stdout,{stderr,abnormal:!!code});
 }
});
after(()=>save('diagnostics'));
