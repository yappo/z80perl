import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m40/reference.mjs';
const cases=[
 ['hint-values-alias','BEGIN {%^H=(x=>7);for(values %^H){$_=8;}}sub f {my @c=caller(0);print $c[10]->{x};}f();',{}],
 ['ordinary-local-elements','$h{x}=7;$h{y}=9;@a=(3,4);{local $h{x}=8;local $a[0]=5;print $h{y},$a[1],":";}print $h{x},$a[0];',{}],
 ['arguments-local-element','sub f { {local $_[0]=8;print $_[1],":";}print $_[0];}f(7,9);',{}],
 ['local-element','BEGIN {$^H{x}=7;{local $^H{x}=8;}}sub f {my @c=caller(0);print $c[10]->{x};}f();',{}],
 ['hint-increment','BEGIN {$^H{x}=7;$^H{x}++;}sub f {my @c=caller(0);print $c[10]->{x};}f();',{}],
 ['hint-string-update','BEGIN {$^H{x}="abc";substr($^H{x},0,1)="Z";}sub f {my @c=caller(0);print $c[10]->{x};}f();',{}],

 ['local-scalar-hash','BEGIN {local $^H=0;$^H{x}=7;}BEGIN {print $^H;}',{}],
 ['local-scalar-restore','BEGIN {$^H=4;{local $^H=8;print $^H,":";}print $^H;}',{}],

 ['local-hash-snapshot','BEGIN {$^H{x}=7;{local %^H;$^H{y}=8;}}sub f {my @c=caller(0);print $c[10]->{x},":",$c[10]->{y};}f();',{}],
 ['local-hash-replace','BEGIN {$^H{x}=7;{local %^H=(y=>8);}}sub f {my @c=caller(0);print exists($c[10]->{x})?1:0,":",$c[10]->{y};}f();',{}],
 ['local-hash-delete','BEGIN {$^H{x}=7;{local %^H;delete $^H{x};}}sub f {my @c=caller(0);print exists($c[10]->{x})?1:0;}f();',{}],
 ['detached-hint','BEGIN {$^H{x}=7;our $r=\\$^H{x};delete $^H{x};$$r=8;}sub f {my @c=caller(0);print $c[10]->{x};}f();',{}],

 ['caller32','sub f {my @c=caller(0);print $c[8];} BEGIN {$^H=0x12345678;} f();',{}],
 ['caller-hash','sub f {my @c=caller(0);print $c[10]->{x},":";} BEGIN {$^H{x}=7;} f();BEGIN {$^H{x}=8;} f();',{}],
 ['caller-detached','sub f {my @c=caller(0);print $c[10]->{x},":";$c[10]->{x}=99;} BEGIN {$^H{x}=7;} f();f();',{}],
 ['caller-scope','sub f {my @c=caller(0);print $c[10]->{x},":";} BEGIN {$^H{x}=7;} {BEGIN {$^H{x}=8;} f();} f();',{}],
 ['caller-reference','sub f {my @c=caller(0);print $c[10]->{x},":";} BEGIN {$^H{x}=7;our $r=\\$^H{x};} f();BEGIN {$$r=8;} f();',{}],
 ['eval-strict','BEGIN {$^H|=1024;} eval q{$x=1};print $@;',{}],
 ['eval-hash','BEGIN {$^H{x}=7;} print eval q{BEGIN {print $^H{x},":";} 3};',{}],
 ['require-reset','BEGIN {$^H|=1024;$^H{x}=7;} require A;print $A::x;',{'lib/A.pm':'package A;$x=3;BEGIN {print exists $^H{x}?1:0;}1;'}],
 ['eval-nested','BEGIN {$^H|=1024;} print eval q{my $x=7;eval q{$x+1}};',{}],
];
for(const [name,code,modules] of cases)test('M40 context '+name,async()=>{
 const ref=reference('m40-context-'+name,code,modules);assert.equal(ref.status,0,ref.stderr);
 const x=await ExecutionSession.create(metadata,imageText,[source(code),...Object.entries(modules).map(([name,body])=>({...source(body,name),kind:'module'}))],{maxTstates:200_000_000});const r=run(x);
 assert.equal(r.status,'normal',JSON.stringify({err:r.stderr,exit:r.exitCode,t:r.tstates}));assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
