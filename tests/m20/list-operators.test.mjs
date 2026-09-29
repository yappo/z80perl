import test,{after} from 'node:test';
import fs from 'node:fs';
import assert from 'node:assert/strict';
import {execute,comparePerl,observations,ownershipInvariant,image,abi} from './helpers.mjs';
import {ExecutionSession} from '../../build/m20/session.mjs';
const cases=JSON.parse(fs.readFileSync('tests/m20/list-operator-cases.json'));
for(const c of cases)test('list operator: '+c.name,()=>{
 const code=!c.status?0:c.name.endsWith('-die')?35:c.name.includes('readonly')||c.name.includes('undef-write')?50:51;
 execute(c.name,c.source,{stdout:c.stdout,stderr:c.stderr,code});
 comparePerl(c.name,c.source,c.stdout,{abnormal:!!c.status,stderr:c.stderr});
});
for(const name of ['map-nested','map-closure','map-reference','map-body-return','grep-array-alias','sort-return-nested-map','sort-nested','sort-stable','sort-sub-call','sort-alias'])test('list operator owners at every OP: '+name,()=>{
 const c=cases.find(c=>c.name===name),s=new ExecutionSession({stage:'M20',symbols:abi,origin:image.origin,entry:image.entry},image.binary,c.source);let n=0;
 do{s.start('op');while(s.status==='running')s.advance();const o=s.snapshot();if(o.phase>=2){ownershipInvariant(o,o.valueStack);n++;}}while(s.status==='paused');
 assert.equal(s.snapshot().stdout,c.stdout);assert.equal(s.status,'normal');assert.ok(n>0);
});
after(()=>fs.writeFileSync('build/m20/list-operators-observations.json',JSON.stringify(observations,null,2)+'\n'));
for(const n of [10,100,300])test('list operator repeated lifetime '+n,()=>{
 const source=`my $n=0;while($n<${n}){my @a=(3,1,2);my @b=map {$_*2} grep {$_>1} @a;my @c=sort {$a<=>$b} @b;$n++;}print $n;`;
 const {o}=execute('list-plateau-'+n,source,{stdout:''+n,maxTstates:1000000000,traceLimit:0});
 assert.equal(o.pool.live,1);assert.equal(o.heap.used,0);assert.equal(o.loops.depth,0);
 comparePerl('list-plateau-'+n,source,''+n);
});
for(const n of [8,16,32,64])for(const reversed of [false,true])test(`stable insertion measurements n=${n} reversed=${reversed}`,()=>{
 const a=Array.from({length:n},(_,i)=>reversed?n-i:i+1),count=reversed?n*(n-1)/2:n-1;
 const input=reversed?`my @input;my $i=${n};while($i>0){push @input,$i;$i--;}`:`my @input;my $i=1;while($i<=${n}){push @input,$i;$i++;}`;
 const source=input+`my $calls=0;my @r=sort {$calls++;$a<=>$b} @input;print join(":",@r),"/",$calls;`;
 execute(`sort-cost-${n}-${reversed}`,source,{stdout:Array.from({length:n},(_,i)=>i+1).join(':')+'/'+count,maxTstates:1000000000,traceLimit:0});
 // The order is language semantics; comparison counts are our algorithm, not Perl's.
 const semantic=`my @r=sort {$a<=>$b} (${a.join(',')});print join(":",@r);`;
 comparePerl(`sort-order-${n}-${reversed}`,semantic,Array.from({length:n},(_,i)=>i+1).join(':'));
});
for(const source of ['my $n=sort @v;','sub f {sort {$a<=>$b} (2,1)}my $n=f();'])test('sort scalar context diagnostic: '+source,()=>{
 execute('sort-scalar-rejected',source,{code:54,message:'Z80 sort requires list or void context'});
});
test('sort inherited void context skips comparator',()=>{
 const source='sub f {sort {print "BAD";$a<=>$b} (2,1)}f();print "ok";';execute('sort-inherited-void',source,{stdout:'ok'});comparePerl('sort-inherited-void',source,'ok');
});
test('recursive sub calls inside map preserve all frames',()=>{
 const source='sub f {my $n=shift;return 1 if $n==0;my @r=map {f($n-1)} (1);return $r[0]+1;}print f(5);';execute('map-recursive',source,{stdout:'6'});comparePerl('map-recursive',source,'6');
});
test('list operator nesting has an explicit capacity failure',()=>{
 const source='sub f {my $n=shift;return 1 if $n==0;my @r=map {f($n-1)} (1);return $r[0]+1;}print f(15);';execute('map-depth',source,{code:52,message:'Z80 loop stack capacity error'});
});

for(const source of ['my @r=map {while(0){1}} (1);','my @r=grep {while(0){1}} (1);'])test('unspecified terminal loop result is rejected',()=>{
 execute('list-tail-loop-rejected',source,{code:44,message:'Z80 unspecified loop return value; use explicit return'});
});
test('long flat comma input sorts without consuming nested marks',()=>{
 const source='print sort ('+Array.from({length:64},(_,i)=>i).join(',')+');';const stdout=Array.from({length:64},(_,i)=>String(i)).sort().join('');execute('sort-flat-list',source,{stdout,maxTstates:150000000});comparePerl('sort-flat-list',source,stdout);
});
for(const [source,code,message] of [
 ['print sort ();',22,'Z80 syntax error'],
 ['print map {} (1);',22,'Z80 syntax error'],
 ['my @r=map {{($_,$_*2)}} (1,2);',23,'Z80 unsupported syntax'],
 ['print map $_*2,(1,2);',22,'Z80 syntax error'],
 ['print grep $_>1,(1,2);',22,'Z80 syntax error'],
 ['print sort comparator @x;',23,'Z80 unsupported syntax'],
])test('list operator rejected form: '+source,()=>{
 execute('list-rejected-form',source,{code,message,compileError:true});
});
