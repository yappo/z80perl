import test from 'node:test';
import assert from 'node:assert/strict';
import {fixture,call,add,pause,owners,root,release} from './fixture.mjs';
const cases=[
 ['repeat','my $n=0;while($n<30){eval{my @v=(1,2,3);local $g=7;die "bad\\n"};$n++}print $n;'],
 ['closure','my $f;eval{my $n=4;$f=sub{++$n};die "bad\\n"};print $f->(),$f->();'],
 ['recursive','sub f{my $n=shift;eval{f($n-1) if $n>0;die "x\\n"};die $@ if $n>0}eval{f(70)};print "done";'],
 ['next-unit','$g=3;eval{local $g=9;die "bad\\n"};'],
];
for(const [name,code] of cases)test('M28 releases all owners: '+name,()=>{
 const f=fixture([code,'print "after:",$g;'],add+'\n'+add+'\nlive:\nNOP',{pages:256,maxTstates:1_000_000_000});pause(f);owners(f);assert.equal(root(f,'EX32_DEPTH'),0);assert.equal(root(f,'EX32_VALUE'),0);release(f);
});
// Exhaust physical pages after parsing, while the runtime still has its
// already allocated small records. These test exhaustion before or during
// eval setup. The separate capture test below forces failure after entry.
for(const code of ['eval{die q{'+ 'x'.repeat(9000)+'}};print "bad";','sub f{eval{f()}}f();print "bad";'])test('M28 allocation failure is terminal and all owners can be released: '+code.slice(0,20),()=>{
 const hold=`LD IY,0xE900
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
LD (0xE81A),BC`;
 const give=`LD IY,0xE900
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
JR NZ,return_pages`;
 const f=fixture([code],`${call('machine32_enter')}\n${call('input32_unit')}\n${call('machine32_compile')}\n${hold}\nCALL machine32_execute\nLD (0xE818),A\nlive:\nNOP\n${give}`,{pages:128,maxTstates:500_000_000});pause(f);assert.equal(f.memory.read(0xE818),1);assert.equal(Buffer.from(f.machine.stdout).toString(),'');owners(f);release(f);assert.equal(root(f,'EX32_DEPTH'),0);
});


test('M28 message construction failure after capture begins releases every owner',()=>{
 const f=fixture(['eval{die "message\\n"};print "bad";'],`${call('machine32_enter')}\n${call('input32_unit')}\n${call('machine32_compile')}\nCALL machine32_execute\nLD (0xE818),A\nlive:\nNOP`);
 f.machine.advance(100_000_000,m=>!m.cpu.getState().queueDepth&&m.memory.peekCpu(f.symbols.EX32_CAPTURE,1)[0]===1&&root(f,'EX32_BYTES')!==0);
 assert.equal(f.machine.done,false);assert.equal(f.memory.read(f.symbols.EX32_CAPTURE),1);assert.notEqual(root(f,'EX32_BYTES'),0);
 const at=f.symbols.V32_NAMESPACE+4,previous=f.memory.peekCpu(at,4);
 for(let i=0;i<4;i++)f.memory.write(at+i,0);
 pause(f);
 for(let i=0;i<4;i++)f.memory.write(at+i,previous[i]);
 assert.equal(f.memory.read(0xE818),7);assert.equal(Buffer.from(f.machine.stdout).toString(),'');assert.equal(root(f,'EX32_BYTES'),0);assert.equal(root(f,'EX32_VALUE'),0);owners(f);release(f);
});
