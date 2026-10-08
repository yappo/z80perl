import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {createHash} from 'node:crypto';
import {ByteInput,encodeSources,PerlComputer,loadBankImage} from '../../build/bank/tools.mjs';
import {fixture,call,add,pause,owners,root,release,readU32} from './fixture.mjs';
const im=JSON.parse(fs.readFileSync('build/bank/runtime/image.json')),s=im.kernel.symbols;
const pack=sources=>encodeSources(sources.map(([name,source])=>({name,bytes:new TextEncoder().encode(source)})));
const free=f=>f.memory.read(f.symbols.MM_FREE_COUNT)|(f.memory.read(f.symbols.MM_FREE_COUNT+1)<<8);
for(const tail of [Uint8Array.of(1,0,0),pack([['inner.pl','print 999;']]).slice(0,-3)])test('truncated additional input preserves all previous live values: '+tail.length,()=>{
 const first=pack([['outer.pl','$g=7;my $x=4;$c=sub{++$x};']]),rawInput=new Uint8Array(first.length+tail.length);rawInput.set(first);rawInput.set(tail,first.length);
 const f=fixture([],`${add}\nbefore_inner:\nNOP\n${call('machine32_enter')}\nCALL machine32_source\nLD (0xE818),A\n${call('machine32_restore')}\nlive:\nNOP`,{rawInput});
 pause(f,'BEFORE_INNER');const before=owners(f),ids=new Map([...before.all.get('V32')].map(([id,r])=>[id,r.bytes])),count=free(f),unit=root(f,'M32_UNIT');
 pause(f);assert.equal(f.memory.read(0xE818),36);assert.equal(root(f,'M32_UNIT'),unit);const after=owners(f);assert.equal(after.all.get('V32').size,ids.size);for(const [id,bytes] of ids)assert.deepEqual(after.get('V32',id),bytes);assert.equal(free(f),count);release(f);
});

for(const pages of [64,128])test(`additional source allocation failure preserves existing owners with ${pages} RAM pages`,()=>{
 const f=fixture(['$g=7;my $x=4;$c=sub{++$x};','print q{'+ 'x'.repeat(6000)+'};'],`${add}
LD IY,0xE900
LD BC,0
hold_pages:
PUSH BC
CALL mm_page_alloc
POP BC
JR C,held
LD (IY+0),L
LD (IY+1),H
INC IY
INC IY
INC BC
JR hold_pages
held:
LD (0xE81A),BC
before_inner:
NOP
${call('machine32_enter')}
CALL machine32_source
LD (0xE818),A
${call('machine32_restore')}
live:
NOP
LD IY,0xE900
LD BC,(0xE81A)
return_pages:
PUSH BC
LD L,(IY+0)
LD H,(IY+1)
${call('mm_page_free')}
POP BC
INC IY
INC IY
DEC BC
LD A,B
OR C
JR NZ,return_pages`,{pages});
 pause(f,'BEFORE_INNER');assert.equal(free(f),0);const before=owners(f),values=new Map([...before.all.get('V32')].map(([id,r])=>[id,r.bytes])),unit=root(f,'M32_UNIT');
 pause(f);assert.equal(f.memory.read(0xE818),1);assert.equal(free(f),0);assert.equal(root(f,'M32_UNIT'),unit);const after=owners(f);assert.equal(after.all.get('V32').size,values.size);for(const [id,bytes] of values)assert.deepEqual(after.get('V32',id),bytes);release(f);
});

for(const [sources,code,stdout,stderr] of [
 [[['first.pl','$x=4;'],['second.pl','print ++$x;']],0,'5',''],
 [[['first.pl','sub f {\n 1/0;\n}'],['second.pl','f();']],14,'','Illegal division by zero at first.pl line 2.\n'],
 [[['first.pl','print 4;'],['second.pl','my ;']],29,'4','Z80 syntax error at second.pl line 1.\n'],
 [[['first.pl','print 4;'],['second.pl','die "inner";']],35,'4','inner at second.pl line 1.\n'],
])test('boot consumes named frames and reports the owner of the failing OP: '+sources.at(-1)[1],()=>{
 const m=new PerlComputer({memory:loadBankImage(im),input:new ByteInput(pack(sources)),maxTstates:200_000_000,traceLimit:0}).run();
 assert.equal(m.fault,null);assert.equal(m.exitCode,code);assert.equal(Buffer.from(m.stdout).toString(),stdout);assert.equal(Buffer.from(m.stderr).toString(),stderr);assert.equal(m.cpu.getState().registers.sp,0xfffe);
 // The machine root and global owners survive for inspection after HALT.
 assert.deepEqual(owners({machine:m,memory:m.memory,symbols:s}).problems,[]);
});

test('the unmodified Class::Accessor::Lite source is received fully and fails on unsupported syntax',()=>{
 const bytes=fs.readFileSync('build/m21/reference/Class/Accessor/Lite.pm'),sha=createHash('sha256').update(bytes).digest('hex');assert.equal(bytes.length,6801);assert.equal(sha,'75483b63aa55ff6ee416106b7a9c5147c636e07b0d2b846fd7eec11d862342c1');
 const name='Class/Accessor/Lite.pm',f=fixture([{name,bytes}],`${call('machine32_enter')}\n${call('input32_unit')}\nloaded:\nNOP\nCALL machine32_compile\nLD (0xE818),A\nLD (M32_ERROR),A\nCALL machine32_diagnostic\nlive:\nNOP`,{pages:256});
 pause(f,'LOADED');const v=owners(f),unit=v.get('U32',root(f,'M32_UNIT'));assert.deepEqual(Buffer.from(v.buffer(readU32(unit,24))),bytes);
 pause(f);const view=owners(f),compiler=view.compilers.find(c=>c.id===root(f,'M32_COMPILER')),status=f.memory.read(0xE818),stderr=Buffer.from(f.machine.stderr).toString();assert.notEqual(status,0);assert.notEqual(status,1);assert.equal(status,32);assert.equal(readU32(compiler.state,0x18),3);assert.equal(readU32(compiler.state,0x14),bytes.indexOf('use strict;')+4,'package is accepted; the unsupported use keyword is the next boundary');
 const result={source:bytes.toString(),name,bytes:bytes.length,sha256:sha,status,stderr,line:readU32(compiler.state,0x18),position:readU32(compiler.state,0x14),inputPosition:f.machine.input.position,inputBytes:f.machine.input.bytes.length,tstates:f.machine.cpu.getState().tstates};assert.equal(result.inputPosition,result.inputBytes);release(f);result.finalTstates=f.machine.cpu.getState().tstates;
 fs.writeFileSync('build/bank/b5-cpan-original.json',JSON.stringify({imageSha256:createHash('sha256').update(fs.readFileSync('build/bank/runtime/image.json')).digest('hex'),...result},null,2)+'\n');console.log(JSON.stringify({...result,source:undefined}));
});
