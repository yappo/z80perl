import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from '../bank-b6/fixture.mjs';
import {formatMedia} from '../../tools/m45/media.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
import {ByteInput,encodeSources,StorageDevice} from '../../build/bank/tools.mjs';
const medium=()=>formatMedia([{name:'in',bytes:Buffer.from('あé😀\n')},{name:'bad',bytes:Buffer.from([255])}]);
function at(m,label){const c=m.cpu.getState(),ad=s[label];return !c.queueDepth&&c.registers.pc===ad&&m.memory.locate(ad).page===image.kernel.symbolPages[label]+(ad>=8192?(ad>>>12)-2:0);}
async function until(code,label){const a=await ExecutionSession.create(metadata,imageText,[source(code)],{storageBytes:medium(),maxTstates:450000000});a.machine.advanceObserved(350000000,m=>at(m,label));assert(at(a.machine,label),label);a.pause();return a;}
for(const[name,code,label]of[
 ['fold','my$s=chr(0x3c2);print $s=~/\\x{3a3}/i?1:0;','UNICODE52_FOLD_FOUND'],
 ['regex-character','my$s=chr(256).chr(128512);while($s=~/(.)/g){print ord($1),pos($s);}','REGEX52_DECODE'],
 ['decode-queue','open my$f,"<:utf8","in";my$s;read($f,$s,1);print ord($s),tell($f);','IO52_INPUT_MORE'],
 ['encoding-fallback','open my$f,"<:encoding(UTF-8)","bad";my$s;while(read($f,$s,1)){print $s,eof($f)||0;}','IO52_QUEUED'],
 ['print-hook','$SIG{__WARN__}=sub{print "W"};open my$f,">","out";print $f "a",chr(256),"b";','IO52_WARNING_RESTORE'],
])test('M52 save restore '+name,async()=>{const a=await until(code,label),b=await ExecutionSession.restore(metadata,imageText,await a.save());const r=run(a),q=run(b);assert.equal(r.exitCode,0,r.stderr);assert.equal(q.tstates,r.tstates);assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());assert.deepEqual(b.machine.storage.bytes,a.machine.storage.bytes);assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);});
for(const[name,code,label,space]of[
 ['encoding-output','open my$f,">:encoding(UTF-8)","out";print $f chr(256);','IO52_ENCODING_OUTPUT','BF_NAMESPACE'],
 ['character-read','open my$f,"<:utf8","in";read($f,my$s,1);','IO52_READ_PREFIX','BF_NAMESPACE'],
 ['wide-warning','$SIG{__WARN__}=sub{print "W"};open my$f,">","out";print $f chr(256);','IO52_WIDE_WARNING','V32_NAMESPACE'],
])test('M52 allocation failure '+name,async()=>{const a=await until(code,label);for(let i=0;i<4;i++)a.memory.write(s[space]+4+i,0);a.machine.run();assert.equal(a.machine.exitCode,7);assert.equal(a.machine.fault,null);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);});
for(const[name,code]of[
 ['unicode-io','open my$f,"<:utf8","in";my$s=<$f>;$s=~s/./X/g;close$f;open$f,">:encoding(UTF-8)","out";print $f $s;close$f;'],
 ['warning-unwind','$SIG{__WARN__}=sub{die "stop\\n"};eval{open my$f,">","out";print $f chr(256);};print "done";'],
])test('M52 final shutdown releases '+name,()=>{const f=kernelFixture('LD HL,128\nCALL machine32_initialize\nJP C,failed\nCALL machine32_enter\nJP C,failed\nCALL machine32_source\nJP C,failed\nCALL machine32_commit\nJP C,failed\nCALL machine32_close\nJP C,failed\nXOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A\nHALT',{pages:128,maxTstates:450000000,input:new ByteInput(encodeSources([source(code)])),storage:new StorageDevice(medium())});f.machine.run();assert.equal(f.machine.exitCode,0);const v=checkBankOwnership(f.memory,f.symbols,{machineRoots:true});assert.deepEqual(v.problems,[]);for(const[tag,records]of v.all)assert.equal(records.size,0,tag);assert.equal(f.memory.read(s.MM_FREE_COUNT)+256*f.memory.read(s.MM_FREE_COUNT+1),111);});
