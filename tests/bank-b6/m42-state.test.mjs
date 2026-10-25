import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m42/reference.mjs';
function at(m,label){const c=m.cpu.getState();return !c.queueDepth&&c.registers.pc===s[label]&&m.memory.locate(s[label]).page===image.kernel.symbolPages[label]+((s[label]>>>12)-2);}
for(const [name,code,label]of [
 ['prototype-parse','sub f ($){print $_[0]}f(7);','SEMANTIC32_SCALAR_PROTOTYPE'],
 ['prototype-call','sub f ($){print $_[0]}my @a=(1,2);f(@a);','PROTOTYPE42_ARGUMENTS'],
 ['quoted-element','my @a=(7);print qq{$a[0]};','QUOTE42_RESTORE'],
 ['quoted-nested-element','my %h=(x=>7);my @a=("x");print qq{$h{qq{$a[0]}}};','QUOTE42_PUSH'],
 ['prototype-eval','my $f=eval q{sub ($){7}};print $f->();','EVAL38_COMPLETE'],
])test('M42 save/restore '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:220_000_000});a.start();
 a.machine.advance(220_000_000,m=>at(m,label));assert.equal(a.machine.done,false,label);assert.ok(at(a.machine,label),"Did not reach "+label);a.pause();
 const b=await ExecutionSession.restore(metadata,imageText,await a.save());const r=run(a),q=run(b),ref=reference('save-'+name,code);
 assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.equal(q.tstates,r.tstates);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
