import test from 'node:test';
import assert from 'node:assert/strict';
import {cases,reference} from '../../tools/m29/reference.mjs';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
for(const [name,code,modules={}] of cases)test('M29 fixed Perl phases: '+name,async()=>{
 const ref=reference(name,code,modules);
 const a=await ExecutionSession.create(metadata,imageText,[source(code),...Object.entries(modules).map(([name,code])=>({...source(code,name),kind:'module'}))]);
 const r=run(a);assert.equal(r.status,ref.status===0?'normal':'abnormal',r.stderr);assert.equal(r.stdout,ref.stdout);
 if(name==='syntax-tail')assert.match(r.stderr,/Z80 syntax error at case.pl line 1/);
 else assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
test('M29 later run units do not repeat initial CHECK/INIT and END waits for all units',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source('CHECK{print "C"}INIT{print "I"}END{print "E1"}print "R1";','first.pl'),source('BEGIN{print "B2"}UNITCHECK{print "U2"}CHECK{print "bad"}INIT{print "bad"}END{print "E2"}print "R2";','second.pl')]);
 const r=run(a);assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,'CIR1B2U2R2E2E1');assert.equal(r.stderr,'');assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
for(const [name,code,prefix] of [
 ['compiler','BEGIN{print "ready";my $n=0;while($n<3){$n++}}END{print "E"}print "R";','ready'],
 ['queued','END{print "E"}print "ready";print "R";','ready'],
 ['end','END{print "ready";print "E"}print "R";','Rready'],
])test('M29 snapshot resumes '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)]);a.start();a.machine.advance(500_000_000,m=>Buffer.from(m.stdout).toString()===prefix);assert.equal(a.machine.done,false);a.pause();run(a,'boundary');
 const b=await ExecutionSession.restore(metadata,imageText,await a.save());const r=run(a),q=run(b);assert.equal(q.status,'normal',q.stderr);assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);assert.equal(q.tstates,r.tstates);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
for(const mode of ['stop','timeout'])test('M29 '+mode+' does not execute END',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source('END{print "bad"}print "ready";while(1){}')],{maxTstates:30_000_000});a.start();a.machine.advance(25_000_000,m=>Buffer.from(m.stdout).toString()==='ready');assert.equal(a.machine.done,false);
 if(mode==='stop')a.stop();else run(a);
 const r=a.observe();assert.equal(r.status,mode==='stop'?'stopped':'timeout');assert.equal(r.stdout,'ready');
});
