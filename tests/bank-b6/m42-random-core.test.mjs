import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m42/reference.mjs';
const cases=[
 ['undef-warning','BEGIN {${^WARNING_BITS}=pack("H*","0000000000000000000004");}my $x;print srand($x);'],
 ['undef-hook','BEGIN {${^WARNING_BITS}=pack("H*","0000000000000000000004");}my $x;$SIG{__WARN__}=sub {$x=7;print "W";};print srand($x),":",$x;'],
 ['seed-text','for my $s ("-18446744073709551615","18446744073709551615","  +42.75  ",".5","0 but true") {print srand($s),":",rand(),";"}'],
 ['seed-overflow','for my $s ("1e3","12bad","bad","18446744073709551616",undef) {print srand($s),":",rand(),";"}'],
 ['seed-warning-hook','my $x="bad";$SIG{__WARN__}=sub {$x=3;srand(42);print "W";};print srand($x),":",rand(),":",$x;'],
 ['seed-fatal','BEGIN {${^WARNING_BITS}=pack("H*","000000c0");}srand(7);eval {srand("bad")};print $@,rand();'],
 ['seeds','for my $s (0,1,42,4294967295,4294967296,-7,1.9) {print srand($s),":";for (1..3) {print rand(),","}print ";"}'],
 ['bounds','srand(7);for my $b (1,0,-10,2.5,"3") {print rand($b),":"}'],
 ['precedence','srand 3;print rand 2+1;print ":";srand(3);print rand(3);'],
 ['eval','srand(7);print rand();print eval q{rand()};print rand();'],
 ['destructor','sub X::DESTROY {print rand()}srand(3);{my $x=bless {},"X";print rand()}print rand();'],
 ['core-control','sub f {CORE::return 7;}print f();for(1..3){CORE::next if $_==1;print $_;CORE::last;}print CORE::do {8};'],
 ['core-die','eval {CORE::die "X\\n"};print $@;'],
 ['core-functions','my @a=(1,2);CORE::push @a,3;print CORE::join(":",@a),CORE::length("ab");'],
 ['core-shadow','sub main::length {7}print CORE::length("abc"),main::length();'],
 ['core-random','CORE::srand(7);print CORE::rand(3);'],
 ['ordinary-names','sub CORE::GLOBAL::foo {7}sub Other::length {8}print CORE::GLOBAL::foo(),Other::length();'],
];
for(const [name,code]of cases)test('M42 random and CORE '+name,async()=>{
 const ref=reference('random-core-'+name,code);assert.equal(ref.status,0,ref.stderr);
 const x=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:250_000_000});const r=run(x);
 assert.equal(r.status,'normal',JSON.stringify({stderr:r.stderr,status:r.status,exit:r.exitCode}));assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(x.memory,s,{machineRoots:true}).problems,[]);
});
