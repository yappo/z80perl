import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m35/reference.mjs';

test('M35 public example agrees with fixed Perl and Web session',async()=>{
 const code=fs.readFileSync('examples/m35/autoload-destroy.pl','utf8'),ref=reference('public',code);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)]),r=run(a);
 const {ExecutionSession:BrowserSession}=await import('../../build/web/session.mjs');
 const b=await BrowserSession.create(metadata,imageText,[source(code)]);
 assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(run(b),r);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
 console.log(JSON.stringify({imageSha256:metadata.imageSha256,tstates:r.tstates,minSp:a.machine.minSp}));
});

test('M35 restores the public execution phase after a destructor callback',async()=>{
 const code='package A;sub DESTROY{print "D"}package main;my $x=bless {},"A";$x=undef;print "after";print 7;';
 const a=await ExecutionSession.create(metadata,imageText,[source(code)]);a.start();
 a.machine.advance(100_000_000,m=>Buffer.from(m.stdout).toString()==='Dafter');
 assert.equal(a.machine.done,false);assert.equal(a.machine.phase,3);assert.equal(a.memory.read(s.M32_PHASE),3);
 const r=run(a);assert.equal(r.stdout,'Dafter7');assert.equal(r.status,'normal');
});

test('M35 bounds nested release callbacks before the Z80 stack limit',async()=>{
 const code='package A;sub DESTROY{my $n=$_[0]->{n};if($n){my $x=bless {n=>$n-1},"A";$x=undef}}package main;my $x=bless {n=>50},"A";$x=undef;';
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{ramPages:512,maxTstates:500_000_000});const r=run(a);
 assert.equal(r.status,'abnormal');assert.equal(a.machine.exitCode,1);assert.equal(a.machine.fault,null);
 assert(a.machine.minSp>=0xf800);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
 console.log(JSON.stringify({nestedReleaseMinSp:a.machine.minSp,tstates:r.tstates}));
});


test('M35 finishes the parent release queue after a destructor resource failure',async()=>{
 const code='package A;sub DESTROY{my $n=$_[0]->{n};if($n){my $x=bless {n=>$n-1},"A";$x=undef}}package main;my $a=[bless({n=>50},"A"),[1,2,3]];$a=undef;';
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{ramPages:512,maxTstates:500_000_000});const r=run(a);
 assert.equal(r.status,'abnormal');assert.equal(a.machine.exitCode,1);assert.equal(a.machine.fault,null);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
