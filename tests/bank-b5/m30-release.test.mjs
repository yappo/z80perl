import test from 'node:test';
import assert from 'node:assert/strict';
import {fixture,call,add,pause,owners,release} from './fixture.mjs';
for(const [name,code] of [
 ['caller','sub f{my @c=caller(0);print $c[3]}f();'],
 ['local','my %h=(a=>1);eval{local $h{a}=2;die "bad\n"};print $h{a};'],
 ['hooks','$SIG{__WARN__}=sub{print $_[0]};{local $SIG{__WARN__}=sub{print "B"};warn "x\n"}warn "y\n";'],
 ['hook-die','$SIG{__DIE__}=sub{die "inner\n"};eval{die "outer\n"};print $@;'],
 ['propagate','package E;sub PROPAGATE{die "inner\n"}package main;eval{$@=bless {},"E";die};print $@;'],
])test(`M30 releases ${name}`,()=>{
 const f=fixture([code],add+'\nlive:\nNOP');pause(f);owners(f);release(f);
});
for(const [point,space,code] of [
 ['HOOK32_HAVE_FRAMES','V32_NAMESPACE','$SIG{__WARN__}=sub{print "bad"};warn "x\\n";'],
 ['HOOK32_SAVE_DIAGNOSTIC','BF_NAMESPACE','$SIG{__WARN__}=sub{print "bad"};warn "x\\n";'],
 ['LOCAL32_MAKE_VALUE','V32_NAMESPACE','my %h=(a=>1);{local $h{a}=2}'],
])test('M30 allocation failure at '+point+' releases partial owners',()=>{
 const f=fixture([code],`${call('machine32_enter')}\n${call('input32_unit')}\n${call('machine32_compile')}\nCALL machine32_execute\nLD (0xE818),A\nlive:\nNOP`);
 const image=JSON.parse(imageTextForFailure());
 f.machine.advance(30_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols[point]&&m.memory.mapping[2]===image.kernel.symbolPages[point]);
 assert.equal(f.machine.done,false);assert.equal(f.machine.cpu.getState().registers.pc,f.symbols[point]);
 const at=f.symbols[space]+4,old=f.memory.peekCpu(at,4);for(let i=0;i<4;i++)f.memory.write(at+i,0);
 pause(f);for(let i=0;i<4;i++)f.memory.write(at+i,old[i]);
 assert.equal(f.memory.read(0xE818),7);assert.equal(Buffer.from(f.machine.stdout).toString(),'');owners(f);release(f);
});
import fs from 'node:fs';
function imageTextForFailure(){return fs.readFileSync('build/bank/runtime/image.json','utf8');}
