import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m42/reference.mjs';
const cases=[
 ['local-args','sub f {local @_=(9);package DB;my @c=caller(0);print join(",",@DB::args)}f(7,8);'],
 ['unshift','sub f {my $x=shift;my $y=shift;unshift @_,9;package DB;my @c=caller(0);print join(",",@DB::args)}my ($a,$b,$c)=(1,2,3);f($a,$b,$c);'],
 ['replace','sub f {shift;@_=(9);package DB;my @c=caller(0);print join(",",@DB::args)}f(7,8);'],
 ['dead-write','sub f {package DB;my @c=caller}{my $x=7;f($x);}$DB::args[0]=8;print $DB::args[0];'],
 ['current','sub f {package DB;my @c=caller(0);package main;print join(",",@DB::args)}f(7,8);'],
 ['alias','sub f {package DB;my @c=caller;package main;$DB::args[0]=9;print $_[0]}my $x=7;f($x);print $x;'],
 ['depth','sub g {package DB;my @c=caller(1);print join(",",@DB::args)}sub f {g(3)}f(7,8);'],
 ['short-packages','@DB::args=(9);package AA;sub f {my @c=caller;print @DB::args}package DA;sub f {my @c=caller;print @DB::args}package main;AA::f(7);DA::f(8);'],
 ['non-db','@DB::args=(9);sub f {my @c=caller;print @DB::args}f(7);'],
 ['outside','@DB::args=(9);{package DB;my @c=caller(99)}print @DB::args;'],
 ['amp','@DB::args=(9);sub g {package DB;my @c=caller;print @DB::args}sub f {&g}f(7);'],
 ['eval','@DB::args=(9);sub f {eval {package DB;my @c=caller(0);print @DB::args;my @d=caller(1);print @DB::args}}f(7);'],
 ['shift','sub f {my $x=shift;package DB;my @c=caller(0);print join(",",@DB::args)}my $x=7;f($x,8);'],
 ['pop','sub f {pop;package DB;my @c=caller(0);print join(",",@DB::args)}f(7,8);'],
 ['weak','our $s="";sub X::DESTROY {$s.="x"}sub f {package DB;my @c=caller} {my $r=bless {},"X";f($r);}print $s;'],
 ['reference','sub f {package DB;my @c=caller;package main;return \\$DB::args[0]}my $x=7;my $r=f($x);$$r=8;print $x;'],
];
for(const [name,code]of cases)test('M42 debugger arguments '+name,async()=>{
 const ref=reference('dbargs-'+name,code);assert.equal(ref.status,0,ref.stderr);
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:250_000_000});const r=run(x);
 if(r.stdout!==ref.stdout||r.stderr!==ref.stderr)console.log({name,expected:ref,actual:{stdout:r.stdout,stderr:r.stderr,status:r.status}});
 assert.equal(r.status,'normal',JSON.stringify({stderr:r.stderr,status:r.status,exit:r.exitCode}));assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});

test('M42 debugger arguments across require',async()=>{
 const code='sub f {require Sample}my $x=7;f($x,8);';
 const body='package DB;my @c=caller(1);print join(":",@DB::args);1;';
 const ref=reference('dbargs-require',code,{'lib/Sample.pm':body});
 const x=await ExecutionSession.create(metadata,imageText,[{...source(body,'lib/Sample.pm'),kind:'module'},source(code)],{maxTstates:220_000_000});const r=run(x);
 assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
