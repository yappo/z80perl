import test from 'node:test';import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from '../bank-b6/fixture.mjs';
import {formatMedia} from '../../tools/m45/media.mjs';import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const medium=()=>formatMedia([{name:'a',bytes:Buffer.from('a\nb\n0')},{name:'lib/A.pm',bytes:Buffer.from('package A;sub value{7}1;')}]);
function at(m,label){const c=m.cpu.getState(),ad=s[label];return !c.queueDepth&&c.registers.pc===ad&&m.memory.locate(ad).page===image.kernel.symbolPages[label]+(ad>=8192?(ad>>>12)-2:0);}
async function until(code,op,label,extra={}){const a=await ExecutionSession.create(metadata,imageText,[source(code)],{storageBytes:medium(),stdinBytes:Buffer.from('in\nend'),maxTstates:300000000,...extra});let r;do{r=run(a,'op');}while(r.status==='paused'&&a.memory.read(s.X32_OP)!==op);assert.equal(r.status,'paused');a.machine.advance(200000000,m=>at(m,label));assert(at(a.machine,label),label);a.pause();return a;}
for(const[name,code,op,label]of[
 ['module-read','require A;print A::value();',100,'MODULE48_READ_NEXT'],
 ['data-buffer','my $x=<DATA>;print $x,scalar(<DATA>);\n__DATA__\na\nb\n',151,'IO48_DATA_READ_NEXT'],
 ['argv-stdin','my $x=<STDIN>;@ARGV=("-");while(<>){print $_,$.;}',151,'IO48_FORWARD_BYTE'],
 ['argv-warning','$SIG{__WARN__}=sub{print "W"};@ARGV=("a","missing","a");my @x=<>;print @x;',151,'IO48_HOOK_RESUME'],
])test('M48 save restore '+name,async()=>{const a=await until(code,op,label),b=await ExecutionSession.restore(metadata,imageText,await a.save());const r=run(a),q=run(b);assert.equal(r.status,'normal',r.stderr);assert.equal(r.exitCode,0,r.stderr);assert.equal(q.tstates,r.tstates);assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());assert.deepEqual(b.machine.storage.bytes,a.machine.storage.bytes);assert.equal(b.machine.stdin.position,a.machine.stdin.position);assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);});
for(const[name,code,op,label,namespace]of[
 ['module-source','require A;',100,'MODULE48_ALLOCATE_SOURCE','BF_NAMESPACE'],
 ['argv-warning-state','$SIG{__WARN__}=sub{print "W"};@ARGV=("missing");my @x=<>;',151,'IO48_SAVE_RECORD','V32_NAMESPACE'],
])test('M48 allocation failure '+name,async()=>{const a=await until(code,op,label);for(let i=0;i<4;i++)a.memory.write(s[namespace]+4+i,0);a.machine.run();assert.equal(a.machine.exitCode,7);assert.equal(a.machine.fault,null);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);});
const {kernelFixture}=await import('../bank-b4/kernel-fixture.mjs');const {ByteInput,encodeSources,StorageDevice,StandardInput}=await import('../../build/bank/tools.mjs');
for(const[name,code]of[
 ['module-data','require A;print A::value(),scalar(<DATA>);\n__DATA__\nbody\n'],
 ['argv-shared','@ARGV=("-");my $x=<>;'],
 ['warning-unwind','$SIG{__WARN__}=sub{die "stop\\n"};@ARGV=("a","missing");eval{my @x=<>};print "ok";'],
])test('M48 all owners released '+name,()=>{const f=kernelFixture('LD HL,128\nCALL machine32_initialize\nJP C,failed\nCALL machine32_enter\nJP C,failed\nCALL machine32_source\nJP C,failed\nCALL machine32_commit\nJP C,failed\nCALL machine32_close\nJP C,failed\nXOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A\nHALT',{pages:128,maxTstates:350000000,input:new ByteInput(encodeSources([source(code)])),storage:new StorageDevice(medium()),stdin:new StandardInput(Buffer.from('in\nend'))});f.machine.run();assert.equal(f.machine.exitCode,0);const v=checkBankOwnership(f.memory,f.symbols,{machineRoots:true});assert.deepEqual(v.problems,[]);for(const[tag,records]of v.all)assert.equal(records.size,0,tag);assert.equal(f.memory.read(s.MM_FREE_COUNT)+256*f.memory.read(s.MM_FREE_COUNT+1),111);});
