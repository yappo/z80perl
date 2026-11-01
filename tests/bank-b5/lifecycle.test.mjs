import test from 'node:test';
import assert from 'node:assert/strict';
import {execFileSync} from 'node:child_process';
import {fixture,call,add,pause,owners,root,release,readU32,load,save,set} from './fixture.mjs';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
import {finish} from '../bank-runtime/fixture.mjs';
const text=f=>Buffer.from(f.machine.stdout).toString();
const perl=sources=>execFileSync('build/m0/reference/perl-5.44.0/perl',['-Ibuild/m0/reference/perl-5.44.0/lib','-e',sources.map(s=>'{'+s+'}').join('\n')],{encoding:'utf8'});

test('three sources share globals, retain an old closure/unit, and release everything at shutdown',()=>{
 const sources=['my $n=3;$c=sub {++$n};sub old{return 7}$g=10;','$g+=2;print $c->(),":",old(),":",$g;','print ":",$c->(),":",$g;'];
 const f=fixture(sources,`${add}\n${add}\n${add}\nlive:\nNOP`);pause(f);assert.equal(text(f),perl(sources));
 const v=owners(f);assert.equal(v.all.get('U32').size,2);assert.equal(v.contexts.length,1);assert.equal(v.compilers.length,0);
 for(const u of v.all.get('U32').values())assert.equal(readU32(u.bytes,24),0,'source released while unit remains');
 assert.equal(v.vector(root(f,'M32_FRAMES')).length,0);assert.equal(f.machine.input.position,f.machine.input.bytes.length);release(f);
});

for(const [source,error] of [['my ;',29],['print 1/0;',14]])test(`inner failure ${error} preserves previous execution and globals`,()=>{
 const sources=['$g=7;my $n=1;$c=sub {++$n};',source,'print $g,":",$c->();'];
 const f=fixture(sources,`${add}\n${load('M32_UNIT')}\n${save('0xE810')}\n${load('M32_EXECUTION')}\n${save('0xE814')}\n${call('machine32_enter')}\nCALL machine32_source\nLD (0xE818),A\n${call('machine32_restore')}\nlive:\nNOP\n${add}`);
 pause(f);assert.equal(f.memory.read(0xE818),error);assert.equal(root(f,'M32_UNIT'),readU32(f.memory.peekCpu(0xE810,4)));assert.equal(root(f,'M32_EXECUTION'),readU32(f.memory.peekCpu(0xE814,4)));owners(f);release(f);assert.equal(text(f),'7:2');
});

test('restore without a saved frame rejects without discarding the live unit',()=>{
 const f=fixture(['print 7;'],`${add}\nCALL machine32_restore\nLD (0xE818),A\nlive:\nNOP`);pause(f);assert.equal(f.memory.read(0xE818),12);assert.ok(root(f,'M32_UNIT'));owners(f);release(f);assert.equal(text(f),'7');
});

test('a sub published by an inner run remains owned after that run fails',()=>{
 const f=fixture(['$g=1;','sub published{return 7}print 1/0;','print published();'],`${add}\n${call('machine32_enter')}\nCALL machine32_source\nLD (0xE818),A\n${call('machine32_restore')}\n${add}\nlive:\nNOP`);
 pause(f);assert.equal(f.memory.read(0xE818),14);assert.equal(text(f),'7');const v=owners(f);assert.equal(v.all.get('U32').size,2);release(f);
});

for(const pages of [17,18,19,20,21,22,23,24,25,26,28,32])test(`initialization and shutdown recover all memory with ${pages} RAM pages`,()=>{
 // Native globals and IO destruction now exceed the old 20M budget. Keep
 // the all-memory-recovered assertion, including the known 26/28-page failures.
 const f=kernelFixture(`LD HL,${pages}\nCALL machine32_initialize\nLD (0xE818),A\nCALL machine32_close\nJP C,failed\n${finish}`,{pages,maxTstates:100_000_000});f.machine.run();assert.equal(f.machine.exitCode,0,JSON.stringify(f.machine.result()));assert.equal(f.memory.read(f.symbols.MM_FREE_COUNT)|(f.memory.read(f.symbols.MM_FREE_COUNT+1)<<8),pages-17);assert.deepEqual(owners(f).problems,[]);
});
