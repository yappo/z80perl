import test from 'node:test';import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from '../bank-b6/fixture.mjs';
import {formatMedia} from '../../tools/m45/media.mjs';import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';import {ByteInput,encodeSources,StorageDevice} from '../../build/bank/tools.mjs';
const medium=()=>formatMedia([{name:'file',bytes:Buffer.from('a\nb\n')}]);
function at(m,label){const c=m.cpu.getState(),ad=s[label];return !c.queueDepth&&c.registers.pc===ad&&m.memory.locate(ad).page===image.kernel.symbolPages[label]+(ad>=8192?(ad>>>12)-2:0);}
async function until(code,label){const a=await ExecutionSession.create(metadata,imageText,[source(code)],{storageBytes:medium(),maxTstates:350000000});a.machine.advanceObserved(250000000,m=>at(m,label));assert(at(a.machine,label),label);a.pause();return a;}
for(const[name,code,label]of[
 ['numeric-warning','$^W=1;open(my $f,"<","file");my $n;$SIG{__WARN__}=sub{print "W"};my $s;print read($f,$s,1,$n),$s;close($f);','WARNING41_HOOK_RESUME'],
 ['handle-warning','$^W=1;my $f;$SIG{__WARN__}=sub{print "W"};my $s;read($f,$s,1);','IO49_CAST_RESUME'],
 ['implicit-close','$^W=1;$SIG{__WARN__}=sub{print "W"};{open(my $f,">","file");read($f,my $s,1);}print "done";','IO49_CLOSE_RESUME'],
 ['weak-local-input','open(my $f,"<","file");my $x=<$f>;{local $.;open(my $g,"<","file");my $y=<$g>;}print $.;','IO47_LINE_RESTORE'],
])test('M49 save restore '+name,async()=>{const a=await until(code,label),b=await ExecutionSession.restore(metadata,imageText,await a.save());const r=run(a),q=run(b);assert.equal(r.exitCode,0,r.stderr);assert.equal(q.tstates,r.tstates);assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());assert.deepEqual(b.machine.storage.bytes,a.machine.storage.bytes);assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);});
for(const[name,code,label]of[
 ['temporary-handle','sub fh{open(my $f,"<","file");return $f}my $s;read(fh(),$s,1);','IO49_KEEP_TEMPORARY_HANDLE'],
 ['close-diagnostic','{open(my $f,">","file");read($f,my $s,1);}','IO49_CLOSE_GV_INVOKE'],
])test('M49 allocation failure '+name,async()=>{const a=await until(code,label);for(let i=0;i<4;i++)a.memory.write(s.V32_NAMESPACE+4+i,0);a.machine.run();assert.equal(a.machine.exitCode,7);assert.equal(a.machine.fault,null);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);});
for(const[name,code]of[
 ['weak-input','{open(my $f,"<","file");my $x=<$f>;}warn "after";'],
 ['local-argv','@ARGV=("file");{local *ARGV;@ARGV=("file");my @x=<>;}my @y=<>;'],
 ['close-warning','$SIG{__WARN__}=sub{print "W"};{open(my $f,">","file");read($f,my $s,1);}'],
 ['warning-unwind','$SIG{__WARN__}=sub{die "stop\n"};eval{open(my $f,">","file");read($f,my $s,1);};'],
])test('M49 all owners released '+name,()=>{const f=kernelFixture('LD HL,128\nCALL machine32_initialize\nJP C,failed\nCALL machine32_enter\nJP C,failed\nCALL machine32_source\nJP C,failed\nCALL machine32_commit\nJP C,failed\nCALL machine32_close\nJP C,failed\nXOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A\nHALT',{pages:128,maxTstates:350000000,input:new ByteInput(encodeSources([source(code)])),storage:new StorageDevice(medium())});f.machine.run();assert.equal(f.machine.exitCode,0);const v=checkBankOwnership(f.memory,f.symbols,{machineRoots:true});assert.deepEqual(v.problems,[]);for(const[tag,records]of v.all)assert.equal(records.size,0,tag);assert.equal(f.memory.read(s.MM_FREE_COUNT)+256*f.memory.read(s.MM_FREE_COUNT+1),111);});
