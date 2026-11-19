import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,metadata,imageText,source,run,s} from '../bank-b6/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
// Exercise the current Z80 machine's initialization, including standard IO.
// Direct compiler fixtures do not establish the runtime's global owners.
async function check(name,code,mode){
 const p=reference('sort-regression-'+name.replaceAll(/[^a-z0-9]/gi,'-'),code);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:800000000});run(a);
 const r=a.observe({maxRows:1024});assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);assert.equal(p.status,0);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
 if(mode!==undefined)assert.deepEqual(r.ops.filter(o=>o.kind===93).map(o=>o.operand),[mode]);
}
const cases=[
 ['empty','my @x=();print sort {$a<=>$b} @x;',1],
 ['singleton','my @x=(4);print sort {$a<=>$b} @x;',1],
 ['numeric','my @x=(3,1,2,1,-4,32767,-32768);print join q{,},sort {$a<=>$b} @x;',1],
 ['reverse','my @x=(3,1,2,1,-4,32767,-32768);print join q{,},sort {$b<=>$a} @x;',2],
 ['string','my @x=(q{a},q{},q{abc},q{a},q{A});print join q{:},sort {$a cmp $b} @x;',3],
 ['string reverse','my @x=(q{a},q{},q{abc},q{a},q{A});print join q{:},sort {$b cmp $a} @x;',4],
 ['default','my @x=(3,10,2,1);print join q{:},sort @x;',3],
 ['side effect','my $n=0;my @x=(3,1,2);print sort {$n++;$a<=>$b} @x;print $n;',0],
 ['lexical','my $a=0;my $b=0;my @x=(3,1,2);print sort {$a<=>$b} @x;',0],
 ['return','my @x=(3,1,2);print sort {return $a<=>$b} @x;',0],
 ['stable aliases','my @x=(2,1,2,1,2,1);my $i=0;foreach (sort {$a<=>$b} @x){$_=++$i;}print join q{,},@x;',1],
 ['stable strings','my @x=(q{b},q{a},q{b},q{a});my $i=0;foreach(sort @x){$_=++$i;}print join q{,},@x;',3],
];
for(const [name,code,mode] of cases)test('sort specialization and ownership: '+name,()=>check(name,code,mode));
for(const n of [2,3,7,16,17,32,65])for(const shape of ['ascending','descending','mixed','duplicates']){
 const values=Array.from({length:n},(_,i)=>shape==='ascending'?i:shape==='descending'?n-i:shape==='mixed'?(i*43+11)%n:i%3);
 const source=`my @x=(${values.join(',')});print join q{,},sort {$a<=>$b} @x;`;
 test(`natural merge ${shape}/${n}`,()=>check(shape+'-'+n,source));
}
