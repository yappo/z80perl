import test from 'node:test';import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from '../bank-b6/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
import {ByteInput,encodeSources} from '../../build/bank/tools.mjs';
function at(m,label){const c=m.cpu.getState(),ad=s[label];return !c.queueDepth&&c.registers.pc===ad&&m.memory.locate(ad).page===image.kernel.symbolPages[label]+(ad>=8192?(ad>>>12)-2:0);}
async function until(code,label){const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:450000000});a.machine.advanceObserved(300000000,m=>at(m,label));assert(at(a.machine,label),label);a.pause();return a;}
for(const[name,code,label]of[
 ['core-publication','my $f=\\&CORE::length;print $f->(\"abc\");','CORE51_SLOT_CLEAR'],
 ['conversion','my $s=chr(233).chr(255);utf8::upgrade($s);print length($s),ord($s);','UNICODE51_PIECE_WRITE'],
 ['character-offset','my $s=chr(256).chr(257).chr(258);print ord(substr($s,1,1)),index($s,chr(258));','UNICODE51_OFFSET'],
 ['mixed-key','my $b=chr(233);my $u=$b;utf8::upgrade($u);my %h=($b=>3);print $h{$u};','UNICODE51_KEY_LOOP'],
 ['destructor','package A;sub DESTROY{my $s=chr(233);utf8::upgrade($s);print length($s),ord($s)}package main;my $v=bless {},"A";$v=undef;print "done";','UNICODE51_PIECE_WRITE'],
])test('M51 save restore '+name,async()=>{const a=await until(code,label),b=await ExecutionSession.restore(metadata,imageText,await a.save());const r=run(a),q=run(b);assert.equal(r.exitCode,0,r.stderr);assert.equal(q.tstates,r.tstates);assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);});
for(const[name,label,space]of[
 ['conversion-buffer','UNICODE51_TRANSFORM_END','BF_NAMESPACE'],
 ['converted-scalar','UNICODE51_TRANSFORM_FINISH','V32_NAMESPACE'],
])test('M51 allocation failure '+name,async()=>{const a=await until('my $s=chr(233);utf8::upgrade($s);print length($s);',label);for(let i=0;i<4;i++)a.memory.write(s[space]+4+i,0);a.machine.run();assert.equal(a.machine.exitCode,7);assert.equal(a.machine.fault,null);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);});
test('M51 all owners released',()=>{const code='my $s=chr(233).chr(256);my %h=($s=>1);my $r=\\substr($s,1,1);$$r=chr(128512);utf8::encode($s);utf8::decode($s);sub f :prototype($$;$){return $_[0].$_[1]}print length(f($s,chr(255)));';const f=kernelFixture('LD HL,128\nCALL machine32_initialize\nJP C,failed\nCALL machine32_enter\nJP C,failed\nCALL machine32_source\nJP C,failed\nCALL machine32_commit\nJP C,failed\nCALL machine32_close\nJP C,failed\nXOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A\nHALT',{pages:128,maxTstates:450000000,input:new ByteInput(encodeSources([source(code)]))});f.machine.run();assert.equal(f.machine.exitCode,0);const v=checkBankOwnership(f.memory,f.symbols,{machineRoots:true});assert.deepEqual(v.problems,[]);for(const[tag,records]of v.all)assert.equal(records.size,0,tag);assert.equal(f.memory.read(s.MM_FREE_COUNT)+256*f.memory.read(s.MM_FREE_COUNT+1),111);});

for(const [name,label,space] of [['core-cv','CORE51_SLOT_ALLOCATE_CV','V32_NAMESPACE'],['core-rv','CORE51_SLOT_ALLOCATE_RV','V32_NAMESPACE']])test('M51 lazy CORE allocation failure '+name,async()=>{const a=await until('my $f=\\&CORE::length;print $f->("abc");',label);for(let i=0;i<4;i++)a.memory.write(s[space]+4+i,0);a.machine.run();assert.equal(a.machine.exitCode,7);assert.equal(a.machine.fault,null);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);});
test('M51 class component allocation failure',async()=>{const a=await until('my $c=chr(233);my $o=bless {},$c;print ref($o);','UNICODE51_TRANSFORM_END');for(let i=0;i<4;i++)a.memory.write(s.BF_NAMESPACE+4+i,0);a.machine.run();assert.equal(a.machine.exitCode,7);assert.equal(a.machine.fault,null);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);});
