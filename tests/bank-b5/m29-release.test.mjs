import test from 'node:test';
import assert from 'node:assert/strict';
import {fixture,call,add,pause,owners,release} from './fixture.mjs';
for(const [name,code] of [
 ['queued','my $x;BEGIN{$x=7}END{print $x}CHECK{$x++}print $x;'],
 ['sub-seed','sub f{my $x;BEGIN{$x=7}END{print $x}print $x}f();'],
 ['anonymous-seed','my $f=sub{my $x;BEGIN{$x=7}END{print $x}};$f->();'],
 ['end-load','END{print "E"}print "R";'],
])for(const execute of [false,true])test(`M29 releases ${name}, execute END=${execute}`,()=>{
 const f=fixture([code],add+'\nlive:\nNOP\n'+(execute?'XOR A\n'+call('phase32_finish'):''),{pages:256,maxTstates:1_000_000_000});pause(f);owners(f);release(f);
});
test('M29 resource failure before END invocation remains terminal and releases queued owners',()=>{
 const body=add+`
LD HL,(V32_NAMESPACE+4)
LD (0xE818),HL
LD HL,(V32_NAMESPACE+6)
LD (0xE81A),HL
LD HL,0
LD (V32_NAMESPACE+4),HL
LD (V32_NAMESPACE+6),HL
XOR A
CALL phase32_finish
LD (0xE81C),A
LD HL,(0xE818)
LD (V32_NAMESPACE+4),HL
LD HL,(0xE81A)
LD (V32_NAMESPACE+6),HL
live:
NOP`;
 const f=fixture(['END{print "bad"}END{print "bad"}print "R";'],body,{pages:128});pause(f);assert.equal(f.memory.read(0xE81C),7);assert.equal(Buffer.from(f.machine.stdout).toString(),'R');owners(f);release(f);
});
