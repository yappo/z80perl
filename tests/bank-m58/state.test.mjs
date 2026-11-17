import test from 'node:test';import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from '../bank-b6/fixture.mjs';import {formatMedia} from '../../tools/m45/media.mjs';import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {fixture,add,pause,owners,release} from '../bank-b5/fixture.mjs';
function at(m,label){const c=m.cpu.getState(),ad=s[label];return !c.queueDepth&&c.registers.pc===ad&&m.memory.locate(ad).page===image.kernel.symbolPages[label]+(ad>=8192?(ad>>>12)-2:0);}
const code='open(my$f,"+<","file");open(my$g,"+<&",$f);seek($g,2,0);print $f "X";close($g);print $f "Y";close($f);';
for(const label of ['IO58_SHARE_READY','IO58_STORE_ACTIVE'])test('M58 snapshot '+label,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{storageBytes:formatMedia([{name:'file',bytes:Buffer.from('ABCDE')}]),maxTstates:250000000});a.machine.advanceObserved(200000000,m=>at(m,label));assert(at(a.machine,label),label);a.pause();
 const b=await ExecutionSession.restore(metadata,imageText,await a.save()),r=run(a),q=run(b);assert.equal(r.exitCode,0,r.stderr);assert.equal(q.tstates,r.tstates);assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());assert.deepEqual(b.machine.storage.bytes,a.machine.storage.bytes);assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
for(const[name,code]of [
 ['duplicate','open(my$f,">&STDOUT");my$g=$f;close$f;print "ok";'],
 ['live-duplicates','open(my$f,">&STDOUT");open(my$g,">&",$f);print $g "ok";'],
 ['layers-local','$|=1;{local$|=0;my@l=PerlIO::get_layers(\\*STDOUT);print scalar@l;}print $|;'],
 ['unwind','eval{open(my$f,">&STDOUT");die "stop\\n"};print "ok";'],
])test('M58 final release '+name,()=>{const f=fixture([code],add+'\nlive:\nNOP',{pages:256,maxTstates:250000000});pause(f);owners(f);release(f);});

test('M58 shared-position allocation failure leaves no unpublished owner',async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{storageBytes:formatMedia([{name:'file',bytes:Buffer.from('ABCDE')}]),maxTstates:250000000});a.machine.advanceObserved(200000000,m=>at(m,'IO58_SHARE_ALLOCATE'));assert(at(a.machine,'IO58_SHARE_ALLOCATE'));for(let i=0;i<4;i++)a.memory.write(s.BF_NAMESPACE+4+i,0);a.machine.run();assert.equal(a.machine.exitCode,7);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
