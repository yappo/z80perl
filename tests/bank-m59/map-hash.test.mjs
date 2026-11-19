import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from '../bank-b6/fixture.mjs';
import {fixture,add,pause,owners,release} from '../bank-b5/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const cases=[
 ['copy','my @a=({a=>1},{a=>2});my @b=map {{ %{$_} }} @a;$b[0]{a}=7;print $a[0]{a},":",$b[0]{a},":",$b[1]{a};'],
 ['unbraced','my @a=({a=>1});my @b=map {{ %$_ }} @a;print $b[0]{a};'],
 ['empty','my @b=map {{}} (1,2);print scalar(@b),":",ref($b[0]);'],
 ['literal','my @b=map {{a=>$_}} (1,2);print $b[0]{a},$b[1]{a};'],
 ['trivia','my @b=map { # outer\n # hash follows\n {a=>$_}} (1,2);print $b[0]{a},$b[1]{a};'],
 ['grep','print join ":",grep {{a=>$_}} (1,2);'],
 ['sort','print join ":",sort {{a=>1};$a<=>$b} (3,1,2);'],
 ['nested','my @b=map {{a=>[map {{b=>$_}} (3,4)]}} (1,2);print $b[1]{a}[0]{b};'],
 ['blocks','sub f {{my $x=3;print $x;}return 4;} { { print f(); }} my @b=map {{a=>$_}} (5);print $b[0]{a};'],
 ['references','my $x=7;my $r=\\$x;sub f {8} my $c=\\&f;print $$r,$c->();'],
];
for(const [name,code] of cases)test('M59 list block leading hash '+name,async()=>{
 const p=reference('m59-map-hash-'+name,code);assert.equal(p.status,0,p.stderr);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000}),r=run(a);
 assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
test('M59 hash expectation survives saving between braces',async()=>{
 const code=cases[0][1],a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000});
 const label='LEXER32_BRACE_EMIT',address=s[label],page=image.kernel.symbolPages[label]+(address>>>12)-2;
 const at=m=>{const c=m.cpu.getState();return !c.queueDepth&&c.registers.pc===address&&m.memory.locate(address).page===page&&m.memory.read(s.CC59_LEX_HASH_TERM)===1;};
 a.machine.advanceObserved(100000000,at);assert(at(a.machine));a.pause();
 const b=await ExecutionSession.restore(metadata,imageText,await a.save()),r=run(a),q=run(b);
 assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,'1:7:2');assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);assert.equal(q.tstates,r.tstates);
 assert.deepEqual(a.memory.snapshot(),b.memory.snapshot());assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
test('M59 nested hash maps release all owners',()=>{
 const f=fixture([cases[7][1]],add+'\nlive: NOP',{pages:256,maxTstates:200000000});pause(f);owners(f);release(f);
});
