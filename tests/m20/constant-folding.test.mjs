import test,{after} from 'node:test';
import assert from 'node:assert/strict';
import {execute,comparePerl,save,abi,image,ownershipInvariant} from './helpers.mjs';
import {ExecutionSession} from '../../build/m20/session.mjs';
const readonly='Modification of a read-only value attempted at case.pl line 1.\n';
const cases=[
 ['arithmetic','print 1+2*3,":",-9/2,":",+(3+4);','7:-4:7',true],
 ['strings','print "ab"."cd",length("hello"),join("-","a",1,"b");','abcd5a-1-b'],
 ['boolean','print "[",!1,"]",!0,defined(1),"a" eq "b",2<3;','[]111'],
 ['selection','print 0&&2,1&&2,0||2,1||2,0?3:4,1?3:4,0//3,undef//3;','02214303'],
 ['normal-sub','sub BAR {43}print BAR();','43'],
 ['constant-sub','sub BAR () {43}print BAR(),BAR;','4343'],
 ['constant-expression-sub','sub BAR () {1+6*7}print BAR+BAR();','86'],
 ['constant-conditional-sub','sub BAR () {1?43:44}print BAR;','43'],
 ['constant-string-sub','sub BAR () {"ab"."cd"}print BAR;','abcd'],
 ['constant-length-sub','sub BAR () {length("abcd")}print BAR;','4'],
 ['constant-join-sub','sub BAR () {join("-","a","b")}print BAR;','a-b'],
 ['constant-leading-void','sub BAR () {1;43}print BAR;','43'],
 ['explicit-return','sub BAR () {return 43}print BAR;','43'],
 ['side-effect','sub BAR () {print "side:";43}print BAR();','side:43'],
 ['variable-body','my $x=43;sub BAR () {$x}print BAR; $x++;print BAR;','4344'],
 ['code-reference','sub BAR () {43}my $r=\\&BAR;print $r->();','43'],
 ['definition-point','print BAR();sub BAR () {43}print BAR();','4343'],
 ['redefinition','sub BAR () {1}print BAR;sub BAR () {2}print BAR;','12'],
 ['same-redefinition','sub BAR (){43}sub BAR (){43}print BAR;','43'],
 ['variable-copy','my $s="ab"."cd";print substr($s,1,2,"X"),"/",$s;','bc/aXd'],
 ['dynamic-temporary','my $s="ab";print substr($s."cd",1,2,"X"),"/",$s;','bc/ab'],
 ['ordinary-sub-temporary','sub BAR {43}print substr(BAR(),0,1,"x");','4'],
 ['explicit-return-temporary','sub BAR () {return "abcd"}print substr(BAR(),1,2,"X");','bc'],
 ['folded-argument','sub f {$_[0]++;print $_[0]}f(1+2);','4'],
 ['folded-string-argument','sub f {$_[0].="x";print $_[0]}f("a"."b");','abx'],
 ['constant-sub-argument','sub BAR (){43}sub f {$_[0]++;print $_[0]}f(BAR());print BAR;','4443'],
 ['constant-ref-argument','sub BAR (){43}my $r=\\&BAR;sub f {$_[0]++;print $_[0]}f($r->());print BAR;','4443'],
 ['folded-loop','for(1+2){$_++;print $_;}','4'],
 ['folded-map','my @a=map {$_++;$_} (1+2,2+3);print @a;','46'],
 ['folded-grep','my @a=grep {$_++;1} (1+2,2+3);print @a;','46'],
 ['empty-list-dead-branch','if(0){print 1/();}print "ok";','ok'],
 ['empty-join','print "[",join("x",()),"]";','[]'],
 ['skip-zero','if(0){print 1/(1-1);}print "ok";','ok'],
 ['short-skip','print 0 && (1/0),1 || (1/0);','01'],
 ['unary-plus-string','print +"abc";','abc'],
 ['unary-plus-lvalue','my $s="abcd";print substr(+$s,1,2,"X"),$s;','bcaXd'],
 ['prototype-capture','sub A () {my $x=3;sub B {$x} $x}print A();print B();','33'],
];
for(const [name,source,stdout,integer=false] of cases)test('constant folding: '+name,()=>{
 const stderr=name==='redefinition'?'Constant subroutine BAR redefined at case.pl line 1.\n':'';
 const {o}=execute('fold-'+name,source,{stdout,stderr});comparePerl('fold-'+name,source,stdout,{integer,stderr});
 const kinds=o.trace.map(t=>o.ops[t.id-1].kind);
 if(['arithmetic','strings','constant-expression-sub','constant-conditional-sub','constant-length-sub','constant-join-sub'].includes(name))assert.ok(!kinds.some(k=>[abi.OP_ADD,abi.OP_MULTIPLY,abi.OP_DIVIDE,abi.OP_NEGATE,abi.OP_CONCAT,abi.OP_LENGTH,abi.OP_STRING_JOIN].includes(k)),name);
 if(name.startsWith('constant-')&&!['constant-ref-argument','constant-sub-argument'].includes(name))assert.ok(!kinds.includes(abi.OP_ENTERSUB),name);
 if(['normal-sub','explicit-return','side-effect','variable-body','definition-point'].includes(name))assert.ok(kinds.includes(abi.OP_ENTERSUB),name);
});
for(const [name,expression,preamble=''] of [
 ['concat','"ab"."cd"'],['nested-concat','"a"."b"."cd"'],['add','20+23'],['negate','-43'],['division','9/2'],['length','length("abc")'],['join','join("-","ab","cd")'],['comparison','1<2'],['not','!0'],['defined','defined(1)'],
 ['sub','BAR()','sub BAR () {43}'],['sub-bare','BAR','sub BAR () {43}'],['sub-code-ref','$r->()','sub BAR () {43}my $r=\\&BAR;'],['sub-expression','BAR()+1','sub BAR (){42}'],
])test('folded value is readonly for substr: '+name,()=>{
 const source=`${preamble}print substr(${expression},0,1,"X");`;
 execute('fold-readonly-'+name,source,{code:abi.E_READONLY,stderr:readonly});comparePerl('fold-readonly-'+name,source,'',{abnormal:true,stderr:readonly});
});
for(const expression of ['43','!1','1<2','defined(1)'])test('literal/boolean arguments remain readonly: '+expression,()=>{
 const source=`sub f {$_[0]++} f(${expression});`;
 execute('fold-immutable-argument',source,{code:abi.E_READONLY,stderr:readonly});comparePerl('fold-immutable-argument',source,'',{abnormal:true,stderr:readonly});
});
for(const source of ['sub F (){43} F(1);','sub F (){F(1)}','use constant FOO=>1;','sub F ($) {43}'])test('unsupported use and invalid prototype calls: '+source,()=>{
 execute('fold-reject',source,{code:source.startsWith('use')?23:source.includes('($)')?23:22,message:source.startsWith('use')||source.includes('($)')?'Z80 unsupported syntax':'Z80 syntax error',compileError:true});
});
test('redefinition diagnostic uses definition line',()=>{
 const source='sub F (){1}\nsub F (){\n2\n}\nprint F;',stderr='Constant subroutine F redefined at case.pl line 2.\n';
 execute('fold-redefinition-line',source,{stdout:'2',stderr});comparePerl('fold-redefinition-line',source,'2',{stderr});
});
test('folding defers numeric type and division errors until execution',()=>{
 execute('fold-skip-type','if(0){print "x"+1;} print "ok";',{stdout:'ok'});
 execute('fold-zero','print 1/(1-1);',{code:33,message:'Illegal division by zero'});
 execute('fold-type','print "1"+2;',{code:5,message:'Z80 numeric type error'});
});
test('inlined calls keep source lines for later runtime failures',()=>{
 const source='sub F () {1}\nF()/0;';
 execute('fold-call-line',source,{code:33,message:'Illegal division by zero',line:2});
 comparePerl('fold-call-line',source,'',{abnormal:true,stderr:'Illegal division by zero at case.pl line 2.\n'});
 execute('fold-call-type-line','sub F (){1}\nF()+"x";',{code:5,message:'Z80 numeric type error',line:2});
});
test('folding keeps signed16 wrapping at every operation',()=>{
 execute('fold-wrap','print +(32767+1)/2,":",300*300/2,":",-32768/-1;',{stdout:'-16384:12232:-32768'});
});
test('compile and OP snapshots retain accurate constant, CV and owner metadata',()=>{
 const source='sub BAR () {"a"."b"}my $r=\\&BAR;sub f{$_[0].="x";print $_[0]}f($r->());print BAR;';
 const session=new ExecutionSession({stage:'M20',symbols:abi,origin:image.origin,entry:image.entry},image.binary,source);
 session.start('compile');while(session.status==='running')session.advance();
 const ready=session.snapshot();assert.equal(ready.pool.live,0);assert.ok(ready.units.find(u=>u.name==='BAR').constantBody);assert.ok(!ready.units.find(u=>u.name==='BAR').anonymous);
 do{session.start('op');while(session.status==='running')session.advance();const o=session.snapshot();if(o.phase>=2)ownershipInvariant(o,o.valueStack);}while(session.status==='paused');
 assert.equal(session.snapshot().stdout,'abxab');assert.equal(session.status,'normal');
 comparePerl('fold-code-owner',source,'abxab');
});
after(()=>save('constant-folding'));
