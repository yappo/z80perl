import test from 'node:test';import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image}from '../bank-b6/fixture.mjs';
import {formatMedia}from '../../tools/m45/media.mjs';
import {checkBankOwnership}from '../../tools/shared/bank-inspect.mjs';
for(const[kind,body]of[['syntax','my $x=;'],['closure-syntax','my$x;sub broken {(1+2)=~s/a/b/;}'],['die','die "load failed\\n";']])test('M59 tied FETCH require failure '+kind,async()=>{
 const code='package A;sub TIEHASH {bless {},$_[0]}sub FETCH {require "Broken.pm"}package main;my%h;tie %h,"A";eval{print $h{x}};print $@;';
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{storageBytes:formatMedia([{name:'lib/Broken.pm',bytes:Buffer.from(body)}]),maxTstates:200000000});
 const r=run(a);assert.equal(r.status,'normal',r.stderr);assert(r.stdout.includes('Compilation failed')||r.stdout.includes('load failed'),r.stdout);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});

import {fixture,add,pause,owners,release} from '../bank-b5/fixture.mjs';
const cls='package A;sub TIEHASH {bless {},$_[0]}sub FETCH {$_[0]->{$_[1]}}sub STORE {$_[0]->{$_[1]}=$_[2]}package main;';
for(const [name,body]of [['normal','my%h;tie %h,"A";$h{x}=7;print $h{x};'],['exception','package A;sub FETCH {die "fetch failed\\n"}package main;my%h;tie %h,"A";eval{print $h{x}};']])test('M59 tie releases all owners '+name,()=>{
 const f=fixture([cls+body],add+'\nlive:\nNOP',{pages:256,maxTstates:250000000});pause(f);owners(f);release(f);
});
function at(m,label){const c=m.cpu.getState(),ad=s[label];return !c.queueDepth&&c.registers.pc===ad&&m.memory.locate(ad).page===image.kernel.symbolPages[label]+(ad>=8192?(ad>>>12)-2:0);}
test('M59 tied STORE snapshot preserves the suspended assignment',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(cls+'my%h;tie %h,"A";$h{x}=7;print $h{x};')],{maxTstates:250000000});
 let calls=0;a.machine.advanceObserved(200000000,m=>at(m,'CALLBACK59_CALL')&&++calls===2);assert(at(a.machine,'CALLBACK59_CALL'));a.pause();
 const b=await ExecutionSession.restore(metadata,imageText,await a.save()),r=run(a),q=run(b);
 assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,'7');assert.equal(q.tstates,r.tstates);assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
