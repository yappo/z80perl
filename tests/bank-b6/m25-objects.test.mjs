import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';

test('M25 public object example',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(fs.readFileSync('examples/m25/objects.pl','utf8'))]);
 a.start();
 a.machine.advance(a.options.maxTstates, machine => machine.stdout.length > 0);
 assert(a.machine.stdout.length > 0 && !a.machine.done);
 // The lexical object is still alive while print is writing the first line.
 assert(a.observe({maxRows:4096,maxSteps:65536,maxBytes:4*1024*1024}).values.some(v=>v.className==='Record'));
 a.pause();
 const r=run(a);assert.equal(r.status,'normal');assert.equal(r.stdout,'Record:Z80:3\ncalled from:main\n');
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});

test('M25 preserves objects, active methods and caller metadata across saved machine restoration',async()=>{
 const input='package A;sub f{print "ready";my @c=caller;print join(":",@c);print ref($_[0]);}package B;my $o=bless {},"A";$o->f();';
 const a=await ExecutionSession.create(metadata,imageText,[source(input,'objects.pl')]);
 a.start('run');a.machine.advance(100_000_000,m=>Buffer.from(m.stdout).toString()==='ready');
 assert.equal(a.machine.done,false);a.pause();run(a,'boundary');
 const b=await ExecutionSession.restore(metadata,imageText,await a.save());
 const first=run(a),second=run(b);assert.equal(first.status,'normal');assert.equal(second.stdout,'readyB:objects.pl:1A');
 assert.equal(second.stdout,first.stdout);assert.equal(second.tstates,first.tstates);
 assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});

test('M25 caller uses the calling unit after the defining source is released',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source('package A;sub f{my @c=caller;print join(":",@c);}','class.pl'),source('package B;\nA->f();','use.pl')]);
 const r=run(a);assert.equal(r.status,'normal');assert.equal(r.stdout,'B:use.pl:2');
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});

test('M25 one package name survives source release and a restored machine',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[
  source('package main::A;sub f{print ref($_[0]),"|",scalar caller;}','define.pl'),
  source('package A;my $o=bless {},"::A";$o->f();','use.pl')]);
 a.start('run');a.machine.advance(200_000_000,m=>a.memory.peekCpu(s.M32_PHASE,1)[0]===4);
 assert.equal(a.machine.done,false);a.pause();run(a,'boundary');
 const b=await ExecutionSession.restore(metadata,imageText,await a.save());
 const ra=run(a),rb=run(b);assert.equal(rb.status,'normal');
 assert.equal(rb.stdout,'main::A|main::A');assert.equal(rb.stdout,ra.stdout);
 assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());
 assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});

test('M25 runtime creation in one source controls ref in a later source',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[
  source('$o=bless {},"::A";print ref($o),"|";','create.pl'),
  source('package A;print __PACKAGE__,"|",ref($main::o),"|",ref(bless {},"main::A");','reuse.pl')]);
 const r=run(a);assert.equal(r.status,'normal');assert.equal(r.stdout,'::A|::A|::A|::A');
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
