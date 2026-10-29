import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from '../bank-b6/fixture.mjs';
import {formatMedia,inspectMedia} from '../../tools/m45/media.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const medium=()=>formatMedia([{name:'file',bytes:Buffer.from('ABCDE')}]);
function at(m,label){const c=m.cpu.getState();const address=s[label];return !c.queueDepth&&c.registers.pc===address&&m.memory.locate(address).page===image.kernel.symbolPages[label]+(address>=8192?(address>>>12)-2:0);}
async function until(code,op,label,extra={}){const a=await ExecutionSession.create(metadata,imageText,[source(code)],{storageBytes:medium(),maxTstates:180000000,...extra});let r;do{r=run(a,'op');}while(r.status==='paused'&&a.memory.read(s.X32_OP)!==op);assert.equal(r.status,'paused');a.machine.advance(100000000,m=>at(m,label));assert(at(a.machine,label),label);a.pause();return a;}
for(const [name,code,op,label]of[
 ['transfer','open(my $f,"+>","file");print $f "abcd"x2000;seek($f,0,0);my $s;print read($f,$s,9000),length($s);',150,'FS45_WRITE_BYTES'],
 ['warning','$^W=1;open(my $f,"<","file");close($f);$SIG{__WARN__}=sub{print $_[0]};my $n=read($f,my $s,1);print defined($n)?"D":"U";',145,'IO46_HOOK_RESUME'],
 ['print-warning','$^W=1;open(my $f,">","file");my $x;$SIG{__WARN__}=sub{print $_[0]};print $f "a",$x,"b";',150,'WARNING41_PRINT_HOOK_RESUME'],
])test('M46 saves and restores '+name,async()=>{const a=await until(code,op,label);const b=await ExecutionSession.restore(metadata,imageText,await a.save());const r=run(a),q=run(b);assert.equal(r.status,'normal',r.stderr);assert.equal(q.tstates,r.tstates);assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());assert.deepEqual(b.machine.storage.bytes,a.machine.storage.bytes);assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);});
for(const [name,code,op,label,namespace]of[
 ['io-value','open(my $f,"<","file");',143,'IO46_NEW','V32_NAMESPACE'],
 ['io-state','open(my $f,"<","file");',143,'IO46_NEW','BF_NAMESPACE'],
 ['path-copy','open(my $f,"<","file");',143,'IO46_CONTIGUOUS','BF_NAMESPACE'],
 ['read-buffer','open(my $f,"<","file");read($f,my $s,5);',145,'IO46_READ_ALLOCATE','BF_NAMESPACE'],
])test('M46 releases unpublished owners after '+name+' allocation failure',async()=>{const a=await until(code,op,label);for(let i=0;i<4;i++)a.memory.write(s[namespace]+4+i,0);a.machine.run();assert.equal(a.machine.exitCode,7);assert.equal(a.machine.fault,null);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);});
test('M46 read-only media rejects mutation and keeps its bytes',async()=>{const bytes=medium(),a=await ExecutionSession.create(metadata,imageText,[source('my $f;my $r=open($f,">","file");print defined($r)?"D":"U",0+$!;')],{storageBytes:bytes,storageReadOnly:true});const r=run(a);assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,'U30');assert.deepEqual(a.machine.storage.bytes,bytes);});
test('M46 media exhaustion returns undef, errno and the partial position',async()=>{const a=await ExecutionSession.create(metadata,imageText,[source('open(my $f,">","file");my $r=print $f "x"x600;print defined($r)?"D":"U",0+$!,":",tell($f);')],{storageBytes:formatMedia([],{bytes:2048})});const r=run(a);assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,'U28:496');assert.equal(inspectMedia(a.machine.storage.bytes).files[0].bytes.length,496);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);});

// Call final shutdown as well; ordinary sessions retain their final state
// for the debugger, so ownership consistency alone does not prove all-free.
const {kernelFixture}=await import('../bank-b4/kernel-fixture.mjs');
const {ByteInput,encodeSources,StorageDevice}=await import('../../build/bank/tools.mjs');
for(const [name,code]of[
 ['shared','my $g;{open(my $f,"<","file");$g=$f;}my $s;read($g,$s,2);close($g);'],
 ['unwound','eval{open(my $f,"<","file");die "stop\\n"};print "ok";'],
])test('M46 final shutdown frees all file owners '+name,()=>{
 const f=kernelFixture('LD HL,128\nCALL machine32_initialize\nJP C,failed\nCALL machine32_enter\nJP C,failed\nCALL machine32_source\nJP C,failed\nCALL machine32_commit\nJP C,failed\nCALL machine32_close\nJP C,failed\nXOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A\nHALT',{pages:128,maxTstates:180000000,input:new ByteInput(encodeSources([source(code)])),storage:new StorageDevice(medium())});
 f.machine.run();assert.equal(f.machine.exitCode,0);const v=checkBankOwnership(f.memory,f.symbols,{machineRoots:true});assert.deepEqual(v.problems,[]);for(const [tag,records]of v.all)assert.equal(records.size,0,tag);assert.equal(f.memory.read(s.MM_FREE_COUNT)+256*f.memory.read(s.MM_FREE_COUNT+1),111);
});
