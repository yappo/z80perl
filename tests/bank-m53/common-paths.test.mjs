import test from 'node:test';
import assert from 'node:assert/strict';
import {spawnSync} from 'node:child_process';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {checkBankOwnership,readU32} from '../../tools/shared/bank-inspect.mjs';

for (const pages of [32,64]) test(`short byte buffers keep distinct scalar identities and release cache owners (${pages} pages)`,()=>{
 const f=kernelFixture(`LD HL,${pages}
CALL mm_init
CALL mm_small_init
CALL buf_init
CALL vec_init
CALL sv32_init
CALL intern53_enable
CALL make
JP C,failed
LD (0xEC00),HL
LD (0xEC02),DE
CALL sv32_view
CALL sv32_payload_id
LD (0xEC08),HL
LD (0xEC0A),DE
CALL make
JP C,failed
LD (0xEC04),HL
LD (0xEC06),DE
CALL sv32_view
CALL sv32_payload_id
LD (0xEC0C),HL
LD (0xEC0E),DE
LD HL,(0xEC00)
LD DE,(0xEC02)
CALL sv32_release
JP C,failed
LD HL,(0xEC04)
LD DE,(0xEC06)
LD A,0xF0
LD (S32_PORT),A
CALL scalar32_print
JP C,failed
LD HL,(0xEC04)
LD DE,(0xEC06)
CALL sv32_release
JP C,failed
CALL intern53_close
JP C,failed
XOR A
failed:
OUT (0xF2),A
HALT
make:
LD HL,0x6261
LD (S32_BYTES),HL
LD HL,2
LD (S32_LOCAL_LENGTH),HL
JP scalar32_local_pv`,{pages});
 f.machine.run();assert.equal(f.machine.exitCode,0,f.machine.fault);assert.equal(Buffer.from(f.machine.stdout).toString(),'ab');
 const u=at=>readU32(f.memory.peekCpu(at,4));
 assert.notEqual(u(0xEC00),u(0xEC04));
 if(pages>=64)assert.equal(u(0xEC08),u(0xEC0C));else assert.notEqual(u(0xEC08),u(0xEC0C));
 assert.equal(u(f.symbols.BF_NAMESPACE+8),0);assert.equal(u(f.symbols.V32_NAMESPACE+8),0);
});

const cases=[
 ['qualified, long and Unicode method names',String.raw`package A;sub f {7}sub very_long_method_name_for_fallback {8}package B;our @ISA=("main::A");package main;my $o=bless {},"B";print $o->f(),$o->A::f(),$o->very_long_method_name_for_fallback();my $m="f";utf8::upgrade($m);print $o->$m();my $c=chr(233);*{$c."::f"}=sub {9};my $p=bless {},$c;print $p->f(),"\n";`],
 ['change methods after a missing lookup',String.raw`package A;package main;our @o=(bless({},"A"),bless({},"A"));print defined(A->can("f"))?1:0;*A::f=sub {7};print A->f();*A::AUTOLOAD=sub {print "auto\n"};print A->missing();delete $A::{AUTOLOAD};print "end\n";`],
 ['short strings remain mutable through separate scalars',String.raw`my $a=42 . "";my $b=42 . "";substr($a,0,1)="X";utf8::upgrade($b);print "$a:$b:",utf8::is_utf8($a)||0,":",utf8::is_utf8($b)||0,"\n";for(1..40){my $s=$_ . "";if($_==40){print $s;}}`],
];
for(const [name,code] of cases)test('common path: '+name,async()=>{
 const ref=spawnSync('build/m0/reference/perl-5.44.0/perl',['-e','#line 1 "case.pl"\n'+code]);assert.equal(ref.status,0,String(ref.stderr));
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:300000000});const r=run(a);
 assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,String(ref.stdout));assert.equal(r.stderr,String(ref.stderr));
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});

test('global cleanup forgets a negative result before resuming Perl',async()=>{
 // perlobj explicitly leaves global destruction order unpredictable. The Z80
 // runtime walks issued IDs in increasing order, so its second A is visited
 // after B installs DESTROY. Assert that invalidation on this path works;
 // do not impose the reference process's unrelated shutdown order.
 const code=String.raw`package A;package B;sub DESTROY {*A::DESTROY=sub {print "A\n"};print "B\n"}package main;our @a=(bless({},"A"),bless({},"B"),bless({},"A"));print "body\n";`;
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:150000000});const r=run(a);
 assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,'body\nB\nA\n');assert.equal(r.stderr,'');
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
