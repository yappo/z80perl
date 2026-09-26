import test,{after} from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {spawnSync} from 'node:child_process';
import {execute,comparePerl,save,abi,image,ownershipInvariant,observations} from './helpers.mjs';
import {ExecutionSession} from '../../build/m19/session.mjs';
const cases=JSON.parse(fs.readFileSync('tests/m19/array-reference-inputs.json'));
cases.push(
 ['bare-array-list','my @a=1,2,3;print @a;'],
 ['bare-my-list','my($a,$b)=1,2;print $a,$b;'],
 ['bare-list-assignment','($a,$b)=1,2;print $a,$b;'],
 ['single-list-lhs','($a)=1,2;print $a;'],
 ['empty-list-lhs','my $n=(()=(1,2));print $n;'],
 ['assignment-list-many-targets','my @a=(1,2,3,4);my($x,$y);print ((@a,$x,$y)=(5,6,7,8)),scalar @a;'],
 ['array-assignment-output','my @a;print((@a=(1,2,3)),"x");'],
 ['early-return-mark','sub f {print 1,(return 7),3;}print f();'],
 ['void-comma-call','sub f {while(0){}} f(),1;print 2;'],
 ['scalar-comma-array','my @a=(1,2);my $x=(7,@a);print $x;'],
 ['scalar-nested-list','my @a=(1,2);print scalar(1,(3,4),@a);'],
 ['my-array-shadow','@a=(7,8);{my @a=@a;push @a,9;print @a;}print @a;'],
 ['my-list-shadow','$a=7;$b=8;{my ($a,$b)=($a,$b);print $a,$b;}print $a,$b;'],
 ['array-lifetime','{my @a;my $i=0;while($i<20){push @a,"a"."b";$i++;}print scalar @a;}'],
 ['array-cv-release','{my @a=(sub {return 1;},sub {return 2;});my $f=shift @a;print $f->();}'],
 ['qw-braces-nested','my @a=qw{a{b} c};print @a;'],
 ['qw-braces-inner-spaces','my @a=qw{a{ b }c};print scalar @a,":",@a;'],
 ['qw-parens-nested','my @a=qw(a(b) c);print @a;'],
 ['qw-escape','my @a=qw{a\\}b c\\{d e\\\\f};print @a;'],
 ['qw-empty','my @a=qw{};print scalar @a;'],
 ['comma-left-void','sub f {while(0){}} my $x=(f(),2);print $x;'],
 ['list-call-scalar','sub f {return 3;}my @a=(f(),2);print @a;'],
 ['scalar-call-comma','sub f {while(0){}}print scalar(f(),2);'],
 ['warn-empty-array','my @a;warn @a;print 1;']
);
for(const [name,source]of cases)test('array/list: '+name,()=>{
 const env={...Object.fromEntries(Object.entries(process.env).filter(([k])=>!k.startsWith('PERL'))),LC_ALL:'C',LANG:'C'};
 const p=spawnSync('build/m0/reference/perl-5.44.0/perl',['-Ibuild/m0/reference/perl-5.44.0/lib','-e',source],{env});
 assert.equal(p.status,0,name+': native reference');
 const stdout=p.stdout.toString(),stderr=p.stderr.toString().replaceAll(' at -e line ',' at case.pl line ');
 const {o}=execute(name,source,{stdout,stderr});assert.equal(o.marks.depth,0);
 comparePerl(name,source,stdout,{stderr});
});
for(const n of [1,10,100,1000])test('array scope and heap reuse: '+n,()=>{
 const source=`my $i=0;while($i<${n}){my @a=(1,'a'.'b',undef);push @a,$i;my @b=@a;shift @a;unshift @b,7;@a=();$i++;}print $i;`;
 const {o}=execute('array-plateau-'+n,source,{stdout:String(n),maxTstates:300_000_000,traceLimit:0});
 assert.equal(o.pool.live,1);assert.equal(o.heap.live,0);assert.equal(o.marks.depth,0);
 observations.push({name:'array-plateau',iterations:n,pool:o.pool,heap:o.heap,marks:o.marks,tstates:o.tstates});
});
test('all array and closure owners balance at every OP boundary',()=>{
 const source='sub make {my @a=(1,2);return sub {$a[0]++;return $a[0];};}my $f=make();print $f->();my @b=(3,4);@b=@b;push @b,5;shift @b;$f=undef;';
 const s=new ExecutionSession({stage:'M19',symbols:abi,origin:image.origin,entry:image.entry,perl:'5.44.0',binarySha256:'test'},image.binary,source);
 s.start('compile');while(s.status==='running')s.advance();
 let steps=0;while(!s.machine.done){s.start('op');while(s.status==='running')s.advance();const o=s.snapshot();ownershipInvariant(o,o.valueStack);steps++;}
 assert.equal(s.snapshot().status,'normal');assert.equal(s.snapshot().stdout,'2');observations.push({name:'array-owner-steps',source,steps});
});
for(const n of [64,65])test('list mark depth boundary: '+n,()=>{
 const source='my @a=('+Array(n).fill('1').join(',')+');print scalar @a;';
 const {o}=execute('mark-depth-'+n,source,n===64?{stdout:'64'}:{code:abi.E_MARK,message:'Z80 list mark stack error'});
 assert.equal(o.marks.highWater,64);
});
for(const n of [2045,2046])test('array vector heap boundary: '+n,()=>{
 execute('array-vector-'+n,`$a[${n}]=7;print scalar @a;`,n===2045?{stdout:'2046'}:{code:abi.E_HEAP,message:'Z80 string heap capacity error'});
});
test('negative lvalue outside the array fails without extending it',()=>{
 const {o}=execute('negative-lvalue','my @a=(1);$a[-2]=9;',{code:abi.E_ARRAY_INDEX,message:'Z80 array index out of range'});
 assert.equal(o.arrays[0].length,1);
});
test('array index rejects implicit PV to IV conversion',()=>execute('PV-index',"my @a=(1);print $a['0'];",{code:abi.E_TYPE,message:'Z80 numeric type error'}));
for(const source of ['my @a=(1);$#a=3;','my @a=(1);print @a[0];','my @a=(1);splice @a;','print "@a";','my @a;print defined(@a);','if(my @a=(1)){}'])test('deferred array syntax: '+source,()=>{
 const r=new ExecutionSession({stage:'M19',symbols:abi,origin:image.origin,entry:image.entry},image.binary,source);r.start();while(r.status==='running')r.advance();
 assert.equal(r.snapshot().status,'abnormal');assert.equal(r.snapshot().traceCount,0);
});
after(()=>save('arrays'));
