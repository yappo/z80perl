import test from 'node:test';
import assert from 'node:assert/strict';
import {compile} from './compile-fixture.mjs';
import {perl,set} from '../bank-runtime/fixture.mjs';
import {record,u32,buffer} from '../bank-b4/inspect.mjs';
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

for(const [name,source,expected,integer=false] of cases)test('managed constant folding: '+name,()=>{
 const r=compile(source);assert.equal(r.compileError,0);assert.equal(r.runtimeError,0);assert.equal(r.output,expected);if(!integer)assert.equal(r.output,perl(source));
 if(['arithmetic','strings','constant-expression-sub','constant-conditional-sub','constant-length-sub','constant-join-sub'].includes(name))assert.ok(!r.nodes.some(n=>[7,9,10,12,27,88,91].includes(n.kind)),name);
});
for(const expression of ['"ab"."cd"','20+23','-43','9/2','length("abc")','join("-","ab","cd")','1<2','!0','defined(1)'])test('managed folded substr readonly '+expression,()=>{
 const r=compile(`print substr(${expression},0,1,"X");`);assert.equal(r.compileError,0);assert.equal(r.runtimeError,10);
});
for(const expression of ['43','!1','1<2','defined(1)','0?2:3','1&&3'])test('managed immutable argument '+expression,()=>{
 const r=compile(`sub f {$_[0]++} f(${expression});`);assert.equal(r.compileError,0);assert.equal(r.runtimeError,10);
});
for(const source of ['sub F (){43} F(1);'])test('managed prototype rejects arguments '+source,()=>{const r=compile(source);assert.equal(r.compileError,29);});
for(const [source,expected] of [['if(0){print "x"+1;}print "ok";',0],['print 1/(1-1);',14],['print "1"+2;',9]])test('managed folding defers errors '+source,()=>{const r=compile(source);assert.equal(r.compileError,0);assert.equal(r.runtimeError,expected);});
for(const expression of ['1+2','-43','length("abcd")','join("-","a","b")','!0','!1','1<2','"a" eq "b"'])test('managed folded flags '+expression,()=>{
 const r=compile('print '+expression+';',{inspect(f,{nodes}){return nodes.filter(n=>n.kind===1&&u32(n.bytes,16)).map(n=>record(f,'V32_NAMESPACE',u32(n.bytes,16))[1]);}});assert.equal(r.compileError,0);assert.equal(r.runtimeError,0);assert.equal(r.observed.length,1);assert.equal(r.observed[0]&192,/^(1<|!|"a")/.test(expression)?128:192);
});
for(const [before,after,expected,warnings] of [
 ['{1}','(){2}','2',['none']], ['(){1}','{2}','2',['empty','constant']],
 ['(){return 1}','{2}','2',['empty']], ['(){1}','(){1}','1',[]],
 ['(){1}','(){2}','2',['constant']], ['{1}','{2}','2',[]],
])test('managed prototype warning '+before+' / '+after,()=>{
 const source=`sub F ${before}\nsub F ${after}\nprint F();`;
 const expectedError=warnings.map(w=>w==='none'?'Prototype mismatch: sub main::F: none vs () at case.pl line 2.\n':w==='empty'?'Prototype mismatch: sub main::F () vs none at case.pl line 2.\n':'Constant subroutine F redefined at case.pl line 2.\n').join('');
 const r=compile(source);assert.equal(r.compileError,0);assert.equal(r.runtimeError,0);assert.equal(r.output,expected);assert.equal(Buffer.from(r.f.machine.stderr).toString(),expectedError);
});
test('managed prototype warning uses closing line and constant warning definition line',()=>{
 const r=compile('sub F (){1}\nsub F {\n2\n}\nprint F();');assert.equal(r.compileError,0);assert.equal(r.runtimeError,0);assert.equal(r.output,'2');assert.equal(Buffer.from(r.f.machine.stderr).toString(),'Prototype mismatch: sub main::F () vs none at case.pl line 4.\nConstant subroutine F redefined at case.pl line 2.\n');
});
function vectorIds(f,id){const v=record(f,'VC_NAMESPACE',id),bytes=buffer(f,u32(v,8));return Array.from({length:u32(v)},(_,i)=>u32(bytes,i*4));}
for(const n of [1,128,200])test('managed compiler sweeps disconnected folded nodes and constants: '+n,()=>{
 const r=compile('print '+Array(n).fill('1').join('+')+';',{maxTstates:400_000_000,inspect(f,{unit}){
  const opIds=vectorIds(f,u32(unit,4)),av=record(f,'V32_NAMESPACE',u32(unit,12)),constants=vectorIds(f,u32(av,8));
  const live=opIds.filter(Boolean),values=constants.filter(Boolean);
  return {opSlots:opIds.length,live:live.length,constants:values.map(id=>record(f,'V32_NAMESPACE',id))};
 }});assert.equal(r.compileError,0);assert.equal(r.runtimeError,0);assert.equal(r.output,String(n));assert.equal(r.observed.live,4);assert.equal(r.observed.constants.length,1);assert.equal(r.observed.constants[0][1]&32,0);assert.ok(n===1||r.observed.opSlots>r.observed.live);
});
