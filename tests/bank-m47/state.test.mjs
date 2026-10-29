import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from '../bank-b6/fixture.mjs';
import {formatMedia} from '../../tools/m45/media.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const medium=()=>formatMedia([{name:'file',bytes:Buffer.from('a\nb\n0')}]);
function at(m,label){const c=m.cpu.getState(),address=s[label];return !c.queueDepth&&c.registers.pc===address&&m.memory.locate(address).page===image.kernel.symbolPages[label]+(address>=8192?(address>>>12)-2:0);}
async function until(code,op,label,{occurrence=1,...extra}={}){const a=await ExecutionSession.create(metadata,imageText,[source(code)],{storageBytes:medium(),stdinBytes:Buffer.from('a\nb\n0'),maxTstates:250000000,...extra});let r,count=0;do{r=run(a,'op');if(a.memory.read(s.X32_OP)===op)count++;}while(r.status==='paused'&&count<occurrence);assert.equal(r.status,'paused');a.machine.advance(150000000,m=>at(m,label));assert(at(a.machine,label),label);a.pause();return a;}
for(const [name,code,op,label,extra]of[
 ['file-buffer','open(my $f,"<","file");my $a=<$f>;my $b=<$f>;print $a,$b,tell($f),"|",$.;',151,'IO47_RECORD_BYTE',{occurrence:2}],
 ['stdin-buffer','my $a=<STDIN>;my $b=<STDIN>;print $a,$b,tell(STDIN),"|",$.;',151,'IO47_RECORD_BYTE',{occurrence:2}],
 ['refill','open(my $f,"<","file");local $/=undef;print scalar(<$f>);',151,'FS45_READ_COPY',{}],
 ['selected-warning','$^W=1;open(my $f,">","file");my $old=select($f);my $x;$SIG{__WARN__}=sub{select(STDOUT);print "warn"};print "a",$x,"b";select($old);',2,'WARNING41_PRINT_HOOK_RESUME',{}],
])test('M47 saves and restores '+name,async()=>{const a=await until(code,op,label,extra),b=await ExecutionSession.restore(metadata,imageText,await a.save());const r=run(a),q=run(b);assert.equal(r.status,'normal',r.stderr);assert.equal(q.tstates,r.tstates);assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());assert.deepEqual(b.machine.storage.bytes,a.machine.storage.bytes);assert.equal(b.machine.stdin.position,a.machine.stdin.position);assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);});
for(const [name,label,namespace]of[
 ['record-value','IO47_BUILDER_ALLOCATE','V32_NAMESPACE'],
 ['record-buffer','IO47_BUILDER_ALLOCATE','BF_NAMESPACE'],
 ['growth-buffer','IO47_BUILDER_PUT_READY','BF_NAMESPACE'],
])test('M47 keeps ownership valid after '+name+' allocation failure',async()=>{const code='open(my $f,"<","file");local $/=undef;my $s=<$f>;';const a=await until(code,151,label,{storageBytes:formatMedia([{name:'file',bytes:Buffer.from('x'.repeat(200))}])});for(let i=0;i<4;i++)a.memory.write(s[namespace]+4+i,0);a.machine.run();assert.equal(a.machine.exitCode,7);assert.equal(a.machine.fault,null);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);});
const {kernelFixture}=await import('../bank-b4/kernel-fixture.mjs');
const {ByteInput,encodeSources,StorageDevice}=await import('../../build/bank/tools.mjs');
for(const [name,code]of[
 ['buffer-and-select','open(my $f,"<","file");my $x=<$f>;{local $.=10;my $y=<$f>;}my $old=select($f);select($old);'],
 ['exception','eval{open(my $f,"<","file");local $/=\\2;my $x=<$f>;die "stop\\n"};print "ok";'],
])test('M47 final shutdown releases all owners '+name,()=>{const f=kernelFixture('LD HL,128\nCALL machine32_initialize\nJP C,failed\nCALL machine32_enter\nJP C,failed\nCALL machine32_source\nJP C,failed\nCALL machine32_commit\nJP C,failed\nCALL machine32_close\nJP C,failed\nXOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A\nHALT',{pages:128,maxTstates:250000000,input:new ByteInput(encodeSources([source(code)])),storage:new StorageDevice(medium())});f.machine.run();assert.equal(f.machine.exitCode,0);const v=checkBankOwnership(f.memory,f.symbols,{machineRoots:true});assert.deepEqual(v.problems,[]);for(const [tag,records]of v.all)assert.equal(records.size,0,tag);assert.equal(f.memory.read(s.MM_FREE_COUNT)+256*f.memory.read(s.MM_FREE_COUNT+1),111);});
