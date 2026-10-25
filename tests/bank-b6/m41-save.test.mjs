import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m41/reference.mjs';
function at(m,label){const c=m.cpu.getState();return !c.queueDepth&&c.registers.pc===s[label]&&m.memory.locate(s[label]).page===image.kernel.symbolPages[label]+((s[label]>>>12)-2);}
const enable='BEGIN {${^WARNING_BITS}=pack("H*","0000000400000000000004");}';
for(const [name,code,label]of [
 ['mask','BEGIN {${^WARNING_BITS}="x";}print 1;','WARNING41_WRITE'],
 ['scope',enable+'{BEGIN {${^WARNING_BITS}="";}print 1;}my $x;print $x+1;','WARNING41_SCOPE_LEAVE'],
 ['eval',enable+'print eval q{my $x; $x+1;};','HINTS40_EVAL_SEED'],
 ['numeric-right-hook',enable+'my $x=5;my $y="bad";$SIG{__WARN__}=sub {$x=10;};print $x+$y;','WARNING41_HOOK_RESUME'],
 ['numeric-hook',enable+'$SIG{__WARN__}=sub {print "hook:",$_[0]};my $x="bad";print $x+1;','WARNING41_HOOK_RESUME'],
 ['print-hook',enable+'$SIG{__WARN__}=sub {print "hook:",$_[0]};my $x;print "a",$x,"b";','WARNING41_PRINT_HOOK_RESUME'],
 ['compile-hook','BEGIN {$SIG{__WARN__}=sub {print "hook:",$_[0]};}sub f () {1}sub f () {2}print f();','WARNING41_COMPILE_FINISH'],
])test('M41 save/restore '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:220_000_000});a.start();
 a.machine.advance(220_000_000,m=>at(m,label));assert.equal(a.machine.done,false,label);assert.ok(at(a.machine,label),"Did not reach "+label);a.pause();
 const b=await ExecutionSession.restore(metadata,imageText,await a.save());const r=run(a),q=run(b),ref=reference('save-'+name,code);
 assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.equal(q.tstates,r.tstates);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
