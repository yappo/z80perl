import test from 'node:test';
import assert from 'node:assert/strict';
import {fixture,call,pause,owners,root,release,readU32,load,save} from './fixture.mjs';
const outer='my $x=1+2;sub f{return $x}print f(),":",($inner ? $inner->() : 0);';
const setup=`${call('machine32_enter')}\n${call('input32_unit')}\n${load('M32_UNIT')}\n${call('compile32_new')}\n${save('M32_COMPILER')}\n${call('compile32_view')}\nLD A,1\nCALL machine32_phase
outer_steps:
${call('compiler32_step')}
LD HL,(CC32_POSITION)
LD DE,20
OR A
SBC HL,DE
JR C,outer_steps
${load('M32_UNIT')}
${call('unit32_drop_source')}
before_inner:
NOP`;
const finishOuter=`${call('compiler32_parse')}\n${call('machine32_compile_finish')}\n${call('machine32_execute')}\n${call('machine32_commit')}\nlive:\nNOP`;

for(const [inner,error,expected] of [['my $n=7;$inner=sub{$n};',0,'3:7'],['my ;',29,'3:0'],['$g=9;print 1/0;',14,'3:0']])test(`unfinished outer parser survives inner compile/run outcome ${error}`,()=>{
 const f=fixture([outer,inner],`${setup}\n${call('machine32_enter')}\nCALL machine32_source\nLD (0xE818),A\nCALL machine32_commit\nLD (0xE819),A\n${call('machine32_restore')}\nafter_inner:\nNOP\n${finishOuter}`);
 pause(f,'BEFORE_INNER');const originalId=root(f,'M32_COMPILER'),originalMapping=f.memory.mapping[12],page=f.memory.peekPhysical(originalMapping,0,4096),view=owners(f),compiler=view.compilers.find(c=>c.id===originalId);
 assert.ok(readU32(page,0x14)>0&&readU32(page,0x14)<outer.length);assert.notEqual(page[0xc],3);assert.equal(readU32(view.get('U32',root(f,'M32_UNIT')),24),0);
 const parserId=readU32(compiler.state,4),frames=view.vector(parserId),sourceId=readU32(page,0x10);assert.equal(readU32(view.get('BF',sourceId)),1);
 pause(f,'AFTER_INNER');assert.equal(f.memory.read(0xE818),error);assert.equal(f.memory.read(0xE819),12,'commit cannot discard an unfinished outer compiler');assert.equal(root(f,'M32_COMPILER'),originalId);assert.equal(f.memory.mapping[12],originalMapping);assert.deepEqual(f.memory.peekPhysical(originalMapping,0,4096),page);
 const restored=owners(f);assert.deepEqual(restored.vector(parserId),frames);assert.ok(restored.all.get('BF').has(sourceId));
 pause(f);assert.equal(Buffer.from(f.machine.stdout).toString(),expected);owners(f);release(f);
});

test('a busy outer compiler rejects enter without changing its roots or saved frame count',()=>{
 const f=fixture([outer],`${setup}\nLD A,1\nLD (CC32_BUSY),A\nCALL machine32_enter\nLD (0xE818),A\nXOR A\nLD (CC32_BUSY),A\nafter_busy:\nNOP\n${finishOuter}`);
 pause(f,'BEFORE_INNER');const id=root(f,'M32_COMPILER'),mapping=f.memory.mapping[12],n=owners(f).vector(root(f,'M32_FRAMES')).length;
 pause(f,'AFTER_BUSY');assert.equal(f.memory.read(0xE818),12);assert.equal(root(f,'M32_COMPILER'),id);assert.equal(f.memory.mapping[12],mapping);assert.equal(owners(f).vector(root(f,'M32_FRAMES')).length,n);release(f);assert.equal(Buffer.from(f.machine.stdout).toString(),'3:0');
});

for(const name of ['machine32_compile','machine32_compile_finish','machine32_execute','machine32_commit'])test(`unfinished compilation rejects ${name} without losing its state`,()=>{
 const f=fixture([outer],`${setup}\nCALL ${name}\nLD (0xE818),A\nafter_rejection:\nNOP\n${finishOuter}`);
 pause(f,'BEFORE_INNER');const id=root(f,'M32_COMPILER'),mapping=f.memory.mapping[12],page=f.memory.peekPhysical(mapping,0,4096);
 pause(f,'AFTER_REJECTION');assert.equal(f.memory.read(0xE818),12);assert.equal(root(f,'M32_COMPILER'),id);assert.deepEqual(f.memory.peekPhysical(mapping,0,4096),page);owners(f);release(f);
});
