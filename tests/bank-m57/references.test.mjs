import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const cases=[
 ['types','my @a;my %h;my$x=1;my$r=\\$x;for my$v(undef,1,"x",\\$x,\\$r,\\@a,\\%h,sub{1},qr/x/){print builtin::reftype($v)//"-",":";}'],
 ['blessed','my$o=bless {},"A";print builtin::blessed($o),":",builtin::reftype($o),":",builtin::blessed([])//"-";'],
 ['address','my$a=[];my$b=$a;my$c=[];print builtin::refaddr($a)==builtin::refaddr($b),builtin::refaddr($a)!=builtin::refaddr($c),defined builtin::refaddr(1)?1:0;'],
 ['drop','my$r=[];my$w=$r;builtin::weaken($w);print builtin::is_weak($w)?1:0;$r=undef;print defined($w)?1:0;'],
 ['copy','my$r=[];my$w=$r;builtin::weaken($w);my$c=$w;$r=undef;print defined($w)?1:0,builtin::is_weak($c)?1:0;$c=undef;print defined($w)?1:0;'],
 ['unweaken','my$r=[];my$w=$r;builtin::weaken($w);builtin::unweaken($w);$r=undef;print builtin::is_weak($w)?1:0,defined($w)?1:0;'],
 ['undef','my$x;my@a=builtin::weaken($x);my@b=builtin::unweaken($x);print scalar(@a),scalar(@b),builtin::is_weak($x)?1:0;'],
 ['nonreference','eval{builtin::weaken(1)};print $@;eval{builtin::unweaken(1)};print $@;'],
 ['self-assign','my$r=[];my$w=$r;builtin::weaken($w);$w=$w;print builtin::is_weak($w)?1:0;$r=undef;print defined($w)?1:0;'],
 ['array-hash','my$r=[];my@a=($r,$r);my%h=(x=>$r);builtin::weaken($a[0]);builtin::weaken($a[1]);builtin::weaken($h{x});$a[0]=undef;$r=undef;print defined($a[1])?1:0,defined($h{x})?1:0;'],
 ['warn','BEGIN{${^WARNING_BITS}="U"x21;}my$r=[];builtin::weaken($r);my$x=[];builtin::unweaken($x);my$a=[];my$w=$a;builtin::weaken($w);builtin::weaken($w);print "ok";'],
];
for(const[name,code]of cases)test('M57 reference '+name,async()=>{
 const p=reference('m57-'+name,code);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:250000000});
 const r=run(a);
 assert.equal(r.exitCode===0,p.status===0,r.stderr);
 assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
