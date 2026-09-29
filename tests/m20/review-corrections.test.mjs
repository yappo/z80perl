import test,{after} from 'node:test';
import assert from 'node:assert/strict';
import {execute,comparePerl,image,abi,ownershipInvariant,save} from './helpers.mjs';
import {ExecutionSession} from '../../build/m20/session.mjs';

const listCases=[
 ['context','sub f{wantarray?(1,2):3}print scalar(0,f()),";";my @a=(0,f());print join(",",@a);','3;0,1,2'],
 ['order','my $x=0;my $a=(++$x,++$x,++$x);print $x,":",$a;','3:3'],
 ['empty-last','my $x=(1,(2,()));print defined $x;',''],
 ['early-return','sub f{my @a=(1,(return (2,3)),4);return 9}print join(",",f());','2,3'],
 ['argument-aliases','my @a=(1,2,3);sub f{$_[0]++;$_[2]+=4}f($a[0],0,$a[2]);print join(",",@a);','2,2,7'],
 ['ternary-list','my $x=0;my @a=(8,$x?(1,2):(3,4),9);print join(",",@a);','8,3,4,9'],
];
for(const [name,source,stdout] of listCases)test('review flat list '+name,()=>{
 execute('review-flat-'+name,source,{stdout});comparePerl('review-flat-'+name,source,stdout);
 const session=new ExecutionSession({stage:'M20',symbols:abi,origin:image.origin,entry:image.entry},image.binary,source);
 do{session.start('op');while(session.status==='running')session.advance();const o=session.snapshot();if(o.phase>=2)ownershipInvariant(o,o.valueStack);}while(session.status==='paused');
 assert.equal(session.status,'normal');assert.equal(session.snapshot().stdout,stdout);
});

for(const n of [10,25,50])test('review mixed shared release '+n,()=>{
 const source=`{my $r=1;my $n=0;while($n<${n}){my $old=$r;$r={a=>[$old],b=>sub{$old}};$n++;}my $keep=$r;$r=undef;print ref $keep;$keep=undef;}`;
 const {o}=execute('mixed-release-'+n,source,{stdout:'HASH',maxTstates:150000000,traceLimit:0});
 comparePerl('mixed-release-'+n,source,'HASH');
 assert.equal(o.pool.live,0);assert.equal(o.codePool.live,0);assert.equal(o.heap.used,0);assert.ok(o.cpuHighWaterBytes<128);
});
const ro='Modification of a read-only value attempted at case.pl line 1.\n';
const booleanExpressions=['$n==1','$n!=1','$n<2','$n>2','!$n','defined $n','exists $h{x}','$s eq "a"'];
for(const expr of booleanExpressions){
 const init='my $n=1;my %h=(x=>1);my $s="a";';
 for(const write of ['$_[0]=2','$_[0]++','substr($_[0],0,0,"x")'])test('review readonly dynamic boolean '+expr+' / '+write,()=>{
  const source=`${init}sub f{${write}}f(${expr});`;
  execute('readonly-boolean',source,{code:abi.E_READONLY,stderr:ro});comparePerl('readonly-boolean',source,'',{abnormal:true,stderr:ro});
 });
 test('review boolean reference through argument '+expr,()=>{
  const source=init+`sub f{my $r=\\$_[0];$$r=2}f(${expr});`;
  execute('boolean-ref',source,{code:abi.E_READONLY,stderr:ro});comparePerl('boolean-ref',source,'',{abnormal:true,stderr:ro});
 });
 test('review boolean variable copy '+expr,()=>{
  const source=`${init}my $b=${expr};$b=2;$b++;print $b;`;
  execute('boolean-copy',source,{stdout:'3'});comparePerl('boolean-copy',source,'3');
 });
 for(const use of [`for(${expr}){$_=2}`,`map {$_=2} (${expr})`,`grep {$_=2} (${expr})`])test('review boolean alias '+use,()=>{
  const source=init+use+';';execute('boolean-alias',source,{code:abi.E_READONLY,stderr:ro});comparePerl('boolean-alias',source,'',{abnormal:true,stderr:ro});
 });
}
for(const expr of ['!1','!0','1<2','1>2','defined(1)'])test('review constant sub boolean copies '+expr,()=>{
 const source=`sub F(){${expr}}my $r=\\&F;sub f{$_[0]=9;print $_[0]}f(F());f($r->());for(F()){$_=8;print $_}print "[",F(),"]";`;
 const stdout='998['+(['!1','1>2'].includes(expr)?'':'1')+']';execute('constant-bool-copy',source,{stdout});comparePerl('constant-bool-copy',source,stdout);
});
for(const source of [
 'sub f{$_[0]=2}sub g{f(wantarray)}g();',
 'sub f{$_[0]=2}sub g{f(wantarray)}my $x=g();',
 'sub f{$_[0]=2}sub g{f(wantarray)}my @x=g();',
])test('review wantarray readonly '+source,()=>{execute('want-readonly',source,{code:abi.E_READONLY,stderr:ro});comparePerl('want-readonly',source,'',{abnormal:true,stderr:ro});});

for(const word of ['m','s','tr','y','qr']){
 for(const call of [`${word}()`,`${word} # comment\n()`])test('quote-like word does not call a sub: '+call,()=>{
  execute('quote-reject',`sub ${word}{print "wrong"}${call};`,{code:23,message:'Z80 unsupported syntax',compileError:true});
 });
 test('quote-like names in valid name contexts: '+word,()=>{
  const source=`sub ${word}{7}my $f=\\&${word};my %h=(${word}=>3);my $${word}=2;print $f->(),$h{${word}},$${word};`;
  execute('quote-name',source,{stdout:'732'});comparePerl('quote-name',source,'732');
 });
}
for(const word of ['q','qq','qw'])test('implemented quote operators retain sub names: '+word,()=>{
 const source=`sub ${word}{7}my $r=\\&${word};my %h=(${word}=>3);print $r->(),$h{${word}};`;
 execute('quote-existing-name',source,{stdout:'73'});comparePerl('quote-existing-name',source,'73');
});
for(const [before,after,expected,warnings] of [
 ['{1}','(){2}','2',['prototype-none']],
 ['(){1}','{2}','2',['prototype-empty','constant']],
 ['(){return 1}','{2}','2',['prototype-empty']],
 ['(){1}','(){1}','1',[]],
 ['(){1}','(){2}','2',['constant']],
 ['{1}','{2}','2',[]],
])test('prototype redefinition '+before+' / '+after,()=>{
 const source=`sub F ${before}\nsub F ${after}\nprint F();`;
 const stderr=warnings.map(w=>w==='prototype-none'?'Prototype mismatch: sub main::F: none vs () at case.pl line 2.\n':w==='prototype-empty'?'Prototype mismatch: sub main::F () vs none at case.pl line 2.\n':'Constant subroutine F redefined at case.pl line 2.\n').join('');
 execute('prototype-warning',source,{stdout:expected,stderr});comparePerl('prototype-warning',source,expected,{stderr});
});
test('prototype warning uses closing brace while constant warning uses definition start',()=>{
 const source='sub F (){1}\nsub F {\n2\n}\nprint F();';
 const stderr='Prototype mismatch: sub main::F () vs none at case.pl line 4.\nConstant subroutine F redefined at case.pl line 2.\n';
 execute('prototype-lines',source,{stdout:'2',stderr});comparePerl('prototype-lines',source,'2',{stderr});
});
for(const n of [128,129,200])test('intermediate arithmetic constants are reclaimed during parsing: '+n,()=>{
 const source='print '+Array(n).fill('1').join('+')+';';
 const {o}=execute('constant-reuse-'+n,source,{stdout:String(n),maxTstates:100000000});comparePerl('constant-reuse-'+n,source,String(n));
 assert.ok(o.svCount<=16);assert.ok(o.opCount<=12);
});
for(const n of [20,100,200])test('intermediate PVs and OPs are reclaimed during parsing: '+n,()=>{
 const source='sub F(){"kept"}my $r=\\&F;my $s='+Array(n).fill('"xy"').join('.')+';print F(),$r->(),length $s;';
 const stdout='keptkept'+(2*n);const{o}=execute('pv-reuse-'+n,source,{stdout,maxTstates:100000000});comparePerl('pv-reuse-'+n,source,stdout);
 assert.ok(o.constantBytes<2*n+32);assert.ok(o.svCount<24);
});

for(const [name,source,stdout] of [
 ['join-retains-cv','sub F(){"kept"}my $f=\\&F;print join(":",("a"."b"),F(),("c"."d")),$f->();','ab:kept:cdkept'],
 ['constant-address-order','my @a=("x"."y","retained",("a"."b").("c"."d"),"tail");print join(":",@a);','xy:retained:abcd:tail'],
 ['ordinary-sub-and-branch','sub f{print "s";return "a"."b"}if(0){print "unused"."branch"}print f(),"x"."y";','sabxy'],
])test('compiler reuses slots without changing retained constants: '+name,()=>{
 const {o}=execute(name,source,{stdout});comparePerl(name,source,stdout);
 const pvs=o.svs.filter(v=>v.tag===2&&v.length>0).sort((a,b)=>a.address-b.address);
 for(let i=1;i<pvs.length;i++)assert.ok(pvs[i-1].address+pvs[i-1].length<=pvs[i].address,'live nonempty static PV buffers do not overlap');
 assert.ok(o.compileAllocation.liveOps<=o.compileAllocation.opSlots);
 assert.ok(o.compileAllocation.liveStaticSVs<=o.compileAllocation.staticSVSlots);
 assert.ok(o.compileAllocation.constantPeakBytes>=o.constantBytes);
});

after(()=>save("review-corrections"));
