import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {readU32,checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';

test('M23 retains package and our lexical state when parsing resumes from a snapshot',async()=>{
 const input='package A;our $x=3;{package B;our $y=4;print __PACKAGE__,$x,$y;}print __PACKAGE__,$x;';
 const a=await ExecutionSession.create(metadata,imageText,[source(input)]);
 a.start('run');a.machine.advance(100_000_000,m=>m.phase===1&&m.memory.mapping[12]>=17&&readU32(m.memory.peekCpu(s.CC32_POSITION,4))>55&&readU32(m.memory.peekCpu(s.NS32_PACKAGE,4))>0);
 assert.equal(a.machine.done,false);assert.equal(a.machine.phase,1);
 a.pause();run(a,'boundary');const saved=await a.save(),b=await ExecutionSession.restore(metadata,imageText,saved);
 const first=run(a),second=run(b);assert.equal(first.status,'normal');assert.equal(second.stdout,'B34A3');
 assert.equal(second.stdout,first.stdout);assert.equal(second.tstates,first.tstates);
 assert.deepEqual(b.machine.memory.snapshot(),a.machine.memory.snapshot());
 assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});

test('M23 public example runs through the shared CLI and Web session',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(fs.readFileSync('examples/m23/packages.pl','utf8'))]);
 const r=run(a);assert.equal(r.status,'normal');assert.equal(r.stdout,'main: counter\n1:2\n2\n');
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});

test('M23 package scope restoration crosses a physical page of scope frames',async()=>{
 const input='package Root;'+(' {package Inner;'.repeat(260))+'print __PACKAGE__;'+('}'.repeat(260))+'print __PACKAGE__;';
 const a=await ExecutionSession.create(metadata,imageText,[source(input)],{maxTstates:500_000_000});
 const r=run(a);assert.equal(r.status,'normal');assert.equal(r.stdout,'InnerRoot');
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
