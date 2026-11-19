import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const cases=[
 ['method','package A;sub hub{$_[0]{h}}package main;my$c=bless {h=>{ended=>7}},"A";{local $c->hub->{ended};print defined($c->hub->{ended})?1:0;$c->hub->{ended}=3;print $c->hub->{ended}}print $c->hub->{ended};'],
 ['method-once','our$n=0;package A;sub hub{$main::n++;$_[0]{h}}package main;my$c=bless {h=>{x=>7}},"A";{local $c->hub->{x}=3;print $n,":",$c->{h}{x}}print ":",$n,":",$c->{h}{x};'],
 ['array-call','my$a=[1,2,3];sub target{$a}{local target()->[1]=7;print join ":",@$a}print ":",join ":",@$a;'],
 ['nested','my$a=[{x=>[4]}];{local $a->[0]{x}[0]=8;print $a->[0]{x}[0]}print $a->[0]{x}[0];'],
 ['missing-hash','my$h={};{local $h->{x}=7;print exists($h->{x})?1:0}print exists($h->{x})?1:0;'],
 ['missing-array','my$a=[];{local $a->[3]=7;print scalar(@$a),":",$a->[3]}print ":",scalar(@$a);'],
 ['list','my$h={x=>1};my$a=[2];{local($h->{x},$a->[0])=(7,8);print $h->{x},$a->[0]}print $h->{x},$a->[0];'],
 ['self-initializer','our%seen=(base=>1);sub visit{my$n=shift;local%seen=%seen;$seen{$n}=1;visit($n-1) if $n>0;print scalar(keys%seen),":"}visit(2);print scalar(keys%seen);'],
 ['reference-array-rejected','my$a=[1];eval{local @$a=(2)};print $@,scalar(@$a),":",$a->[0];'],
 ['reference-hash-rejected','my$h={x=>1};eval{local %$h=(x=>2)};print $@,scalar(keys%$h),":",$h->{x};'],
 ['single-parentheses','our$x=1;{local($x)=(7,8);print $x}print $x;'],
 ['hash-slice','my$h={a=>1,b=>2};{local @{$h}{qw(a b)}=(7,8);print @$h{qw(a b)}}print @$h{qw(a b)};'],
 ['array-slice','my$a=[1,2];{local @{$a}[0,1]=(7,8);print @$a[0,1]}print @$a[0,1];'],
 ['exception','my$h={x=>1};eval {local $h->{x}=7;die "x\\n"};print $h->{x},":",$@;'],
 ['return','my$h={x=>1};sub f{local $h->{x}=7;return $h->{x}}print f(),":",$h->{x};'],
 ['named','our($x,@a,%h);$x=1;@a=(2);%h=(x=>3);{local($x,@a)=(4,5,6);local %h=(x=>7);print $x,join("",@a),$h{x}}print $x,$a[0],$h{x};'],
 ['length','my@a=(1,2,3);{local $#a;print scalar @a;local $#a=0;print scalar @a}print scalar @a;'],
 ['output-specials',String.raw`{local($\,$",$, )=(undef,"-",":");my@a=(1,2);print "@a",3}print "end";`],
 ['diagnostic-specials','my$n=0;$SIG{__DIE__}=sub{$n++};eval {local($@,$!,$SIG{__DIE__});die "x\\n"};print $n,":",$@;eval{die "y\\n"};print $n,":",$@;'],
];
for(const[name,code]of cases)test('M59 local completed target '+name,async()=>{
 const p=reference('m59-local-target-'+name,code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:180000000}),r=run(a);
 assert.equal(r.exitCode,p.status,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
test('M59 local method element survives a machine snapshot',async()=>{
 const code='package A;sub hub{$_[0]{h}}package main;my$c=bless {h=>{x=>1}},"A";{local $c->hub->{x}=7;print "ready";print $c->{h}{x}}print $c->{h}{x};';
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:180000000});
 a.start();a.machine.advance(120000000,m=>Buffer.from(m.stdout).toString()==='ready');
 assert.equal(a.machine.done,false);a.pause();run(a,'boundary');
 const b=await ExecutionSession.restore(metadata,imageText,await a.save()),r=run(a),q=run(b),p=reference('m59-local-snapshot',code);
 assert.equal(r.exitCode,p.status,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.equal(q.tstates,r.tstates);assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);
 assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());
 assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
