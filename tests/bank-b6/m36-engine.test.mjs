import test from 'node:test';
import assert from 'node:assert/strict';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
import {record,buffer,u32,storedId} from '../bank-b4/inspect.mjs';
import {word} from '../bank-b4/fixture.mjs';
import {patterns,reference,perlString} from '../../tools/m36/reference.mjs';
const save=p=>`LD (${p}),HL\nLD (${p}+2),DE`;
const load=p=>`LD HL,(${p})\nLD DE,(${p}+2)`;
const flags=s=>[...s].reduce((n,c)=>n|({i:1,m:2,s:4,x:8}[c]??0),0);
function pv(label,s,at){return `LD HL,${Buffer.byteLength(s)}
LD DE,0
CALL buf_new
JP C,failed
${save('0xE820')}
${s.length?`LD BC,0\nLD (BF_POS),BC\nLD (BF_POS+2),BC\nCALL buf_page\nJP C,failed\nCALL byte32_map\nEX DE,HL\nLD HL,${label}\nLD BC,${Buffer.byteLength(s)}\nLDIR`:''}
${load('0xE820')}
CALL sv32_make_pv
JP C,failed
${save(at)}
${load('0xE820')}
CALL buf_release
JP C,failed`;}
function execute(pattern,text,modifiers=''){
 const driver=`LD HL,128
CALL mm_init
CALL mm_small_init
CALL buf_init
CALL vec_init
CALL sv32_init
${pv('pattern',pattern,'0xE800')}
${pv('subject',text,'0xE804')}
${load('0xE800')}
LD A,${flags(modifiers)}
CALL regex36_compile
JP C,failed
${save('0xE808')}
LD BC,0xE804
CALL regex36_match
LD (0xE810),A
${save('0xE80C')}
live:
NOP
${load('0xE80C')}
LD A,H
OR L
OR D
OR E
CALL NZ,vec_delete
${load('0xE808')}
CALL vec_delete
${load('0xE800')}
CALL sv32_release
${load('0xE804')}
CALL sv32_release
XOR A
OUT (0xF2),A
HALT
failed:
OUT (0xF2),A
HALT
pattern:
DB ${[...Buffer.from(pattern)].join(',')||0}
subject:
DB ${[...Buffer.from(text)].join(',')||0}`;
 const f=kernelFixture(driver,{maxTstates:200_000_000});
 f.machine.advance(200_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);
 assert.equal(f.machine.done,false,JSON.stringify(f.machine.result()));assert.equal(f.memory.peekCpu(0xE810,1)[0],0);
 const id=storedId(f,0xE80C);let out='no';
 if(id){const v=record(f,'VC_NAMESPACE',id),bytes=buffer(f,u32(v,8));out=Array.from({length:u32(v)},(_,i)=>[u32(bytes,i*8),u32(bytes,i*8+4)].map(n=>n===0xffffffff?'U':n).join(':')).join(',');}
 f.machine.run();assert.equal(f.machine.exitCode,0);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);
 return out;
}
for(const [name,pattern,text,modifiers=''] of patterns)test('M36 Z80 regex match '+name,()=>{
 const code=`my $s=${perlString(text)};if($s =~ qr{${pattern}}${modifiers}){for(my $i=0;$i<@+;$i++){print "," if $i;print defined($-[$i])?$-[$i]:"U",":",defined($+[$i])?$+[$i]:"U"}}else{print "no"}`;
 const ref=reference('engine-'+name,code);assert.equal(ref.status,0,ref.stderr);assert.equal(execute(pattern,text,modifiers),ref.stdout);
});
