import test,{after} from 'node:test';
import fs from 'node:fs';
import assert from 'node:assert/strict';
import {execute,comparePerl,observations,ownershipInvariant,image,abi} from './helpers.mjs';
import {ExecutionSession} from '../../build/m20/session.mjs';
const cases=JSON.parse(fs.readFileSync('tests/m20/string-builtin-cases.json'));
for(const c of cases)test('string builtin: '+c.name,()=>{
 assert.ok(c.status===0||['substr outside of string at case.pl line 1.\n','Modification of a read-only value attempted at case.pl line 1.\n'].includes(c.stderr),c.name);
 execute(c.name,c.source,{stdout:c.stdout,code:c.status?(c.name==='substr-readonly'?abi.E_READONLY:abi.E_SUBSTR):0,stderr:c.stderr});
 comparePerl(c.name,c.source,c.stdout,{abnormal:c.status!==0,stderr:c.stderr});
});
for(const name of ['substr-dynamic-share','substr-self-replacement','substr-alias','substr-missing-alias','substr-missing-hash-alias','substr-nested','substr-closure','join-nested','join-list-return'])test('string builtin ownership at every OP: '+name,()=>{
 const c=cases.find(c=>c.name===name);const s=new ExecutionSession({stage:'M20',symbols:abi,origin:image.origin,entry:image.entry},image.binary,c.source);let n=0;
 do{s.start('op');while(s.status==='running')s.advance();const o=s.snapshot();if(o.phase>=2){ownershipInvariant(o,o.valueStack);n++;}}while(s.status==='paused');
 assert.equal(s.snapshot().stdout,c.stdout);assert.equal(s.status,'normal');assert.ok(n>0);
});
after(()=>fs.writeFileSync('build/m20/string-builtins-observations.json',JSON.stringify(observations,null,2)+'\n'));
for(const n of [10,100,1000])test('string updates release buffers across '+n+' iterations',()=>{
 const source=`my $s="abcd";my $n=0;while($n<${n}){my $copy=$s;my $old=substr($s,1,2,"XY");my $line=join(":",$s,$copy,$old);my $len=length($line);my $pos=index($line,"XY");$n++;}print $n,"/",$s;`;
 const {o}=execute('string-plateau-'+n,source,{stdout:n+'/aXYd',maxTstates:700000000,traceLimit:0});
 assert.equal(o.pool.live,2);assert.equal(o.heap.live,1);assert.equal(o.heap.used,8);
 comparePerl('string-plateau-'+n,source,n+'/aXYd');
});
for(const n of [100,500,1500])test('index repeated prefix scan '+n,()=>{
 const source=`print index("${'a'.repeat(n)}","${'a'.repeat(32)}b");`;
 execute('index-prefix-'+n,source,{stdout:'-1',maxTstates:100000000,traceLimit:0});comparePerl('index-prefix-'+n,source,'-1');
});
test('join uses checked string capacity, including its exact maximum',()=>{
 let source=`my $s="${'a'.repeat(2046)}";my $j=join("",$s,$s);print length($j);`;
 const {o}=execute('join-max-string',source,{stdout:'4092'});assert.equal(o.heap.highWater,4096);comparePerl('join-max-string',source,'4092');
 source=`my $s="${'a'.repeat(2046)}";print join("/",$s,$s);`;
 execute('join-one-byte-over',source,{code:38,message:'Z80 string heap capacity error'});
});
test('replacement failure protects heap when old/new strings coexist',()=>{
 const source=`my $s="${'a'.repeat(2044)}"."";my $old=substr($s,0,2044,"x");`;
 execute('substr-peak-capacity',source,{code:38,message:'Z80 string heap capacity error'});
});
for(const source of ['print index("abc","b","1");','print substr("abc","1",2);','my $s="abc";print substr($s,0,"1","X");'])test('string offsets retain the no string-to-number contract: '+source,()=>{
 execute('string-numeric-type',source,{code:5,message:'Z80 numeric type error'});
});
for(const source of ['print index("abc");','print index("a","b",0,1);','print substr("abc");','print substr("a",0,1,"b",2);','print length(1,2);','print length((1,2));','substr($x,0,1)="X";'])test('reject unsupported string builtin form: '+source,()=>{
 const {o}=execute('string-unsupported',source,{code:source.startsWith('substr(')?23:22,message:source.startsWith('substr(')?'Z80 unsupported assignment target':'Z80 syntax error',compileError:true});assert.equal(o.traceCount,0);
});

test('record the constant-folded temporary readonly difference explicitly',()=>{
 const source='print substr("ab"."cd",1,2,"X");';
 execute('substr-constant-fold-difference',source,{stdout:'bc'});
 comparePerl('substr-constant-fold-difference',source,'',{abnormal:true,stderr:'Modification of a read-only value attempted at case.pl line 1.\n'});
 const reference=observations.at(-1);reference.kind='Perl 5.44.0 known difference';reference.reason='Perl folds the constant concatenation into a read-only constant; this interpreter constructs a writable temporary at runtime.';
});
