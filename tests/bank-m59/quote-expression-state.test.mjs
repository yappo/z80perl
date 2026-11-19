import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from '../bank-b6/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m41/reference.mjs';

test('M59 interpolation lookahead restores its private CPU stack and compiler state',async()=>{
 const code='my $a=[1,2];print "@{[ qq(@{$a}) ]}:end";';
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:180000000});
 const label='QUOTE59_BRACED_CHECK',address=s[label],page=image.kernel.symbolPages[label]+(address>>>12)-2;
 const at=m=>{const q=m.cpu.getState();return !q.queueDepth&&q.registers.pc===address&&m.memory.locate(address).page===page;};
 a.machine.advanceObserved(120000000,at);assert(at(a.machine));a.pause();
 const b=await ExecutionSession.restore(metadata,imageText,await a.save()),r=run(a),q=run(b),p=reference('m59-quote-expression-save',code);
 assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.equal(q.tstates,r.tstates);assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);
 assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());
 assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});

test('M59 saved execution retains logical filenames for older function locations',async()=>{
 const code='#line 8 "one.pl"\nsub a{warn "a"}\n#line 20 "two.pl"\nprint "ready";a();warn "b";';
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:180000000});
 a.start();a.machine.advance(120000000,m=>Buffer.from(m.stdout).toString()==='ready');
 assert.equal(a.machine.done,false);a.pause();run(a,'boundary');
 const b=await ExecutionSession.restore(metadata,imageText,await a.save()),r=run(a),q=run(b),p=reference('m59-line-save',code);
 assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.equal(q.tstates,r.tstates);assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);
 assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());
 assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
