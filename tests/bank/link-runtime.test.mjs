import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {assembleSource,symbolsOf,MemoryController,standardMemoryProfile,PerlComputer,loadBankImage} from '../../build/bank/tools.mjs';
import {createBankMachine} from '../../tools/bank/run.mjs';
import {expandAssembly,linkRuntime} from '../../tools/bank/link-runtime.mjs';

const image=JSON.parse(fs.readFileSync(process.env.BANK_IMAGE_PATH??'build/bank/runtime/image.json'));
function loadAssembly(memory,page,source,origin=0) {
  const im=assembleSource(source,'runtime/bank/test.asm');
  for(const row of im.listing)for(let i=0;i<row.bytes.length;i++) {
    const pos=row.address+i-origin;memory.load(page+(pos>>>12),pos&4095,Uint8Array.of(row.bytes[i]));
  }
  return im;
}
function gateFixture({flags=0,tail=false,recursive=false,page=0x8002,target=0x2000,sp=0xfffe,depth=0,known=false,knownDepth=null,knownSp=null,knownTargetPage=0x8004}={}) {
  const profile=standardMemoryProfile();
  profile.ranges[1].count=Math.max(64,knownTargetPage-0x8000+2);
  const memory=new MemoryController(profile);
  const root=loadAssembly(memory,0x8000,`CPU_STACK_MIN EQU 0xF800\nCPU_STACK_TOP EQU 0xFFFE
BANK_DEPTH EQU 0xF000\nBANK_TARGET_PAGE EQU 0xF002\nBANK_TARGET_ADDR EQU 0xF004
ORG 0\nJP start\nINCLUDE "gateway.inc"
start:\nDI\nLD SP,${sp}\nLD A,${depth}\nLD (BANK_DEPTH),A
LD BC,${0x5500+flags}\nPUSH BC\nPOP AF\nLD BC,0x1122\nLD DE,0x3344\nLD HL,0x5566\nLD IX,0x7788\nLD IY,0x99AA
CALL bank_call\nDW ${page},${target}\nHALT`);
  const s=symbolsOf(root);
  const knownCall=`${knownDepth===null?'':`LD A,${knownDepth}\nLD (BANK_DEPTH),A\n`}${knownSp===null?'':`LD SP,${knownSp}\n`}CALL ${s.BANK_CALL_KNOWN}\nDB ${recursive?2:knownTargetPage&255},2\nDW ${recursive?'0x2000':'0x2FF0'}\nRET`;
  loadAssembly(memory,0x8002,`BANK_DEPTH EQU 0xF000\nORG 0x2000\n${known?knownCall:recursive?`CALL ${s.BANK_CALL}\nDW 0x8002,0x2000\nRET`:`CALL ${tail?s.BANK_JUMP:s.BANK_CALL}\nDW 0x8004,0x2FF0\nRET`}`,0x2000);
  loadAssembly(memory,knownTargetPage,`ORG 0x2FF0\nLD HL,0x1234\nRET Z\nLD HL,0x5678\nRET`,0x2000);
  return {memory,machine:new PerlComputer({memory}),s};
}

test('production gate: nested calls and tail transfers preserve every AF flag and return mapping',()=>{
  for(const tail of [false,true])for(let flags=0;flags<256;flags++) {
    const f=gateFixture({flags,tail}),mapping=f.memory.mapping;f.machine.run();
    const r=f.machine.cpu.getState().registers;
    assert.deepEqual([r.a,r.f,r.b,r.c,r.d,r.e,r.ix,r.iy,r.sp],[0x55,flags,0x11,0x22,0x33,0x44,0x7788,0x99aa,0xfffe]);
    assert.equal(r.h*256+r.l,flags&64?0x1234:0x5678);assert.deepEqual(f.memory.mapping,mapping);assert.equal(f.memory.read(0xf000),0);
  }
});
test('linked known-pair gate preserves AF and all results while changing only low selectors',()=>{
 for(let flags=0;flags<256;flags++){
  const f=gateFixture({flags,known:true}),mapping=f.memory.mapping;f.machine.run();
  const r=f.machine.cpu.getState().registers;
  assert.deepEqual([r.a,r.f,r.b,r.c,r.d,r.e,r.ix,r.iy,r.sp],[0x55,flags,0x11,0x22,0x33,0x44,0x7788,0x99aa,0xfffe]);
  assert.equal(r.h*256+r.l,flags&64?0x1234:0x5678);
  assert.deepEqual(f.memory.mapping,mapping);assert.equal(f.memory.read(0xf000),0);
  assert.equal(f.machine.bankWrites,12); // public entry/return 8; known entry/return 4
 }
});
for(const guard of [{knownDepth:96},{knownSp:0xf840}])test('known-pair gate keeps runtime bounds '+JSON.stringify(guard),()=>{
 const f=gateFixture({known:true,...guard});f.machine.run();
 assert.equal(f.machine.exitCode,81);assert.equal(f.machine.bankWrites,4);
 assert.equal(f.machine.cpu.getState().registers.sp,0xfffe);
});
test('known-pair recursion uses bounded CPU frames and stops at the depth guard',()=>{
 const f=gateFixture({known:true,recursive:true});f.machine.run();
 assert.equal(f.machine.exitCode,81);assert.equal(f.machine.bankWrites,4+95*2);
});
for(const bad of [{page:0x8000},{page:0x803f},{page:0x80ff},{page:0x8100},{page:0x7fff},{target:0x1fff},{target:0x4000},{depth:96},{sp:0xf840}])test(`production gate rejects ${JSON.stringify(bad)} before mapping`,()=>{
  const f=gateFixture(bad);f.machine.run();assert.equal(f.machine.exitCode,81);assert.equal(f.machine.bankWrites,0);assert.equal(f.machine.cpu.getState().registers.sp,0xfffe);
});
for(const page of [0x8040,0x80fe])test('generic gate supports ROM page '+page.toString(16),()=>{
 const f=gateFixture({page,target:0x2ff0,knownTargetPage:page,flags:64}),mapping=f.memory.mapping;
 f.machine.run();const r=f.machine.cpu.getState().registers;
 assert.equal(r.h*256+r.l,0x1234);assert.equal(r.f,64);assert.equal(r.sp,0xfffe);
 assert.deepEqual(f.memory.mapping,mapping);assert.equal(f.memory.read(0xf000),0);
});
test('production gate recursion stops at the Z80 depth guard',()=>{
  const f=gateFixture({recursive:true});f.machine.run();assert.equal(f.machine.exitCode,81);assert.equal(f.machine.bankWrites,96*4);
});
test('all instruction and stack accesses during a partial switch stay outside the code pair',()=>{
  const f=gateFixture({tail:true});let writes=0,reads=0;
  f.machine.options.observeBus=e=>{
    if(e.kind==='io-write'&&e.port>=0x84&&e.port<=0x87){writes++;assert.ok(e.pc<0x2000);}
    if(e.kind==='memory-read'&&writes%4){assert.ok(e.address<0x2000||e.address>=0x4000);reads++;}
    if(e.kind==='memory-write'&&e.address>=0xf800)assert.equal(e.page,15);
  };
  f.machine.run();assert.equal(f.machine.fault,null);assert.equal(writes,12);assert.ok(reads>0);
});

for(const [name,source,expected,exit] of [
  ['arithmetic','my $a=2;my $b=3;print $a+$b;','5',0],
  ['loop','my $i=0;while($i<4){print $i;$i++;}','0123',0],
  ['recursive','sub f{my $n=shift;if($n){return f($n-1)+1}return 0} print f(5);','5',0],
  ['closure','sub f {my $n=4;return sub {$n++}}my $c=f();print $c->(),$c->();','45',0],
  ['dereference lexer','my @r=map {my $n=$_;\\$n} (1,2);print ${$r[0]},${$r[1]};','12',0],
  ['substr',"sub f {$_[0]='X'} my $s='abc';f(substr($s,0,1));print $s;",'Xbc',0],
  ['sort','my @a=(3,1,2);print sort @a;','123',0],
  ['error','print 1/0;','',14],
  ['die',"die 'x';",'',35],
])test('banked current Perl: '+name,()=>{
  const m=createBankMachine(image,source).run();assert.equal(m.fault,null);assert.equal(m.exitCode,exit);assert.equal(Buffer.from(m.stdout).toString(),expected);
  assert.equal(m.cpu.getState().registers.sp,0xfffe);assert.equal(m.memory.read(0xf000),0);
});

test('image rejects duplicate physical pages, overlapping placement and out-of-window placement',()=>{
  for(const change of [m=>m.pages.push(m.pages[0]),m=>m.placements.push(m.placements[0]),m=>m.placements[1].bytes=8193,m=>m.placements[1].origin=0x3000,m=>m.version=2,m=>m.abi=999]) {
    const m=structuredClone(image);change(m);assert.throws(()=>loadBankImage(m));
  }
});

test('boot ROM exposes installed capacity to Z80 reads for multiple profiles',()=>{
  for(const count of [16,256,512]) {
    const memory=loadBankImage(image,{ramPages:count});
    loadAssembly(memory,5,`ORG 0x5000\nLD HL,(${image.bootProfile.cpuAddress+8})\nLD A,L\nOUT (0xF0),A\nLD A,H\nOUT (0xF0),A\nHALT`,0x5000);
    const m=new PerlComputer({memory,entry:0x5000}).run();assert.deepEqual(m.stdout,[count&255,count>>>8]);
  }
});

test('linker rejects a code bank directly reading data from the table bank',()=>{
  const rows=expandAssembly('runtime/m20.asm');
  const row=rows.find(r=>r.file==='runtime/shared/scalar-runtime.inc'&&r.source.includes('LD HL,VALUE_BASE'));
  row.source='LD HL,yypact';
  assert.throws(()=>linkRuntime('build/bank/rejected',rows),/Direct cross-page data reference YYPACT/);
});

test('linker rejects discarding a return address inside a normal bank callee',()=>{
  const rows=expandAssembly('runtime/m20.asm');
  const row=rows.find(r=>r.file==='runtime/shared/reference-lexer.inc'&&r.source.trim()==='m18_emit_deref:');
  row.source='m18_emit_deref: POP HL';
  assert.throws(()=>linkRuntime('build/bank/rejected-stack',rows),/Unbalanced CPU stack/);
});

for(const page of [0x8040,0x80fe])test('known-pair gate supports ROM page '+page.toString(16),()=>{
 const f=gateFixture({known:true,knownTargetPage:page,flags:0x41}),mapping=f.memory.mapping;
 f.machine.run();const r=f.machine.cpu.getState().registers;
 assert.equal(r.h*256+r.l,0x1234);assert.equal(r.f,0x41);assert.equal(r.sp,0xfffe);
 assert.deepEqual(f.memory.mapping,mapping);assert.equal(f.memory.read(0xf000),0);
});
