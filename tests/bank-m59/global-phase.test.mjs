import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from '../bank-b6/fixture.mjs';
import {fixture,add,pause,owners,release} from '../bank-b5/fixture.mjs';
import {reference} from '../../tools/m41/reference.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const cases=[
 ['run','print ${^GLOBAL_PHASE};'],
 ['stages','BEGIN{print ${^GLOBAL_PHASE},":";}UNITCHECK{print ${^GLOBAL_PHASE},":";}CHECK{print ${^GLOBAL_PHASE},":";}INIT{print ${^GLOBAL_PHASE},":";}print ${^GLOBAL_PHASE},":";END{print ${^GLOBAL_PHASE};}'],
 ['strict-package','BEGIN{$^H|=1024;}package A;print ${^GLOBAL_PHASE},":",${^TAINT},":",$^C;'],
 ['reference','BEGIN{$r=\\${^GLOBAL_PHASE};print $$r,":";}print $$r,":";END{print $$r;}'],
 ['reference-type','my$r=\\${^GLOBAL_PHASE};print ref($r),":",builtin::reftype($r);'],
 ['copy','BEGIN{$x=${^GLOBAL_PHASE};}print $x,":",${^GLOBAL_PHASE};'],
 ['runtime-eval','print eval q{BEGIN{print ${^GLOBAL_PHASE},":";}UNITCHECK{print ${^GLOBAL_PHASE},":";} ${^GLOBAL_PHASE}};'],
 ['check-eval','CHECK{eval q{BEGIN{print ${^GLOBAL_PHASE},":";} print ${^GLOBAL_PHASE};};}'],
 ['end-eval','END{eval q{BEGIN{print ${^GLOBAL_PHASE},":";} print ${^GLOBAL_PHASE};};}'],
 ['write','eval{${^GLOBAL_PHASE}="bad"};print $@;'],
 ['local','{local ${^GLOBAL_PHASE};print ${^GLOBAL_PHASE},":";}print ${^GLOBAL_PHASE};'],
 ['local-reference','my$r=\\${^GLOBAL_PHASE};{local ${^GLOBAL_PHASE};print $$r,":",${^GLOBAL_PHASE},":";}print $$r;'],
 ['local-write','eval{local ${^GLOBAL_PHASE}="x";};print $@;'],
 ['alias-write','sub f{$_[0]="x";}eval{f(${^GLOBAL_PHASE})};print $@;'],
 ['destructors','package A;sub DESTROY{print ${^GLOBAL_PHASE},":";}package main;{my$x=bless {},"A";}our$y=bless{},"A";END{print ${^GLOBAL_PHASE},":";}'],
 ['exit-begin','END{print ${^GLOBAL_PHASE},":";}CHECK{print ${^GLOBAL_PHASE},":";}BEGIN{print ${^GLOBAL_PHASE},":";exit 0;}'],
 ['exit-init','INIT{print ${^GLOBAL_PHASE},":";exit 3;}END{print ${^GLOBAL_PHASE};}print "bad";'],
 ['taint','{local ${^TAINT};print ${^TAINT},":";}print ${^TAINT};'],
 ['taint-write','eval{${^TAINT}=1};print $@;'],
 ['taint-local-write','eval{local ${^TAINT}=1};print $@;'],
 ['compile-flag','BEGIN{print $^C,":";}print $^C,":";{local $^C;print $^C;}'],
];
for(const [name,code] of cases)test('M59 global phase '+name,async()=>{
 const p=reference('m59-global-phase-'+name,code),a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:200000000}),r=run(a);
 assert.equal(r.exitCode,p.status,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
test('M59 compile-only mode change is explicitly unsupported',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source('$^C=1;print "bad";')],{maxTstates:100000000}),r=run(a);
 assert.equal(r.exitCode,32);assert.equal(r.stdout,'');assert.match(r.stderr,/Z80 unsupported syntax/);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
const lifetime='BEGIN{$r=\\${^GLOBAL_PHASE};}package A;sub DESTROY{print ${^GLOBAL_PHASE},":";}package main;our$x=bless {},"A";END{print $$r,":";}';
for(const [name,label,phase] of [['END','PHASE32_CALL',5],['DESTRUCT','DESTROY35_GLOBAL_NEXT',6]])test('M59 global phase saves during '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(lifetime)],{maxTstates:200000000}),address=s[label],page=image.kernel.symbolPages[label]+(address>>>12)-2;
 const at=m=>{const c=m.cpu.getState();return !c.queueDepth&&c.registers.pc===address&&m.memory.locate(address).page===page&&m.memory.read(s.GP59_PHASE)===phase;};
 a.machine.advanceObserved(150000000,at);assert(at(a.machine));a.pause();const b=await ExecutionSession.restore(metadata,imageText,await a.save()),r=run(a),q=run(b);
 assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,'END:DESTRUCT:');assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);assert.equal(q.tstates,r.tstates);assert.deepEqual(a.memory.snapshot(),b.memory.snapshot());assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
test('M59 interpreter-state cached values release all owners',()=>{
 const f=fixture(['my$r=\\${^GLOBAL_PHASE};print $$r;{local ${^GLOBAL_PHASE};print ${^GLOBAL_PHASE},${^TAINT},$^C;}'],add+'\nlive: NOP',{pages:256,maxTstates:200000000});pause(f);owners(f);release(f);
});

test('M59 global phase never moves backwards when INIT exits',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source('INIT{exit 0;}END{print ${^GLOBAL_PHASE};}')],{maxTstates:150000000});
 const phases=[];a.machine.options.observeBus=e=>{if(e.kind==='memory-write'&&e.address===s.GP59_PHASE)phases.push(e.value);};
 const r=run(a);assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,'END');assert(phases.includes(3));assert(phases.includes(5));assert(phases.includes(6));
 for(let i=1;i<phases.length;i++)assert(phases[i]>=phases[i-1],phases.join(','));
});
