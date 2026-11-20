import test from 'node:test';
import assert from 'node:assert/strict';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
import {record,buffer,u32,storedId} from '../bank-b4/inspect.mjs';
import {word} from '../bank-b4/fixture.mjs';
import {patterns} from '../../tools/m36/reference.mjs';
const save=p=>`LD (${p}),HL\nLD (${p}+2),DE`;
const load=p=>`LD HL,(${p})\nLD DE,(${p}+2)`;
const flags=s=>[...s].reduce((n,c)=>n|({i:1,m:2,s:4,x:8}[c]??0),0);
export function compile(pattern,modifiers=''){
 const bytes=Buffer.from(pattern);const driver=`LD HL,128
CALL mm_init
CALL mm_small_init
CALL buf_init
CALL vec_init
CALL sv32_init
LD HL,${bytes.length}
LD DE,0
CALL buf_new
JP C,failed
${save('0xE800')}
${bytes.length?`LD BC,0\nLD (BF_POS),BC\nLD (BF_POS+2),BC\nCALL buf_page\nJP C,failed\nCALL byte32_map\nEX DE,HL\nLD HL,pattern\nLD BC,${bytes.length}\nLDIR`:''}
${load('0xE800')}
CALL sv32_make_pv
JP C,failed
${save('0xE804')}
LD A,${flags(modifiers)}
CALL regex36_compile
LD (0xE80C),A
${save('0xE808')}
live:
NOP
${load('0xE808')}
LD A,H
OR L
OR D
OR E
CALL NZ,vec_delete
${load('0xE804')}
CALL sv32_release
${load('0xE800')}
CALL buf_release
XOR A
OUT (0xF2),A
HALT
failed:
OUT (0xF2),A
HALT
pattern:
DB ${bytes.length?[...bytes].join(','):0}`;
 const f=kernelFixture(driver,{maxTstates:150_000_000});
 f.machine.advance(150_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);
 assert.equal(f.machine.done,false,JSON.stringify(f.machine.result()));
 const status=f.memory.peekCpu(0xE80C,1)[0],id=storedId(f,0xE808);
 let nodes=[];if(id){const v=record(f,'VC_NAMESPACE',id),data=buffer(f,u32(v,8));nodes=Array.from({length:u32(v)},(_,i)=>data.slice(i*32,i*32+32));}
 f.machine.run();assert.equal(f.machine.exitCode,0);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);
 return {status,nodes};
}
for(const [name,pattern,text,modifiers=''] of patterns)test('M36 Z80 pattern parser '+name,()=>{
 const {status,nodes}=compile(pattern,modifiers);assert.equal(status,0);assert.ok(nodes.length);assert.ok(u32(nodes[0],4)<nodes.length);
 for(const n of nodes){assert.ok(u32(n,4)<nodes.length);if([3,11,12,1,16,18].includes(n[0]))assert.ok(u32(n,8)<nodes.length||n[0]===3);}
});
test('M36 AST respects sequence/alternative/quantifier precedence',()=>{
 const {nodes}=compile('ab|c+');const root=nodes[u32(nodes[0],4)];assert.equal(root[0],12);
 assert.equal(nodes[u32(root,4)][0],11);const repeat=nodes[u32(root,8)];assert.equal(repeat[0],13);assert.equal(u32(repeat,12),1);assert.equal(u32(repeat,16),0xffffffff);
});
for(const p of ['(?)','[[:digit:]]','(',')','[abc','*x','a{4,2}','(?q:x)','\\p{L}','a{4294967296}'])test('M36 malformed/unsupported pattern '+p,()=>{assert.notEqual(compile(p).status,0);});

test('M36 parser retains the full Unicode escape in the literal node',()=>{
 const {status,nodes}=compile('\\x{100}');
 assert.equal(status,0);
 const literal=nodes[u32(nodes[0],4)];
 assert.equal(literal[0],20);
 assert.equal(u32(literal,24),256);
 assert.equal(u32(literal,28),0);
});
