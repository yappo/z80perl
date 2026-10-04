import test from 'node:test';
import assert from 'node:assert/strict';
import {fixture,run} from '../bank-compiler/fixture.mjs';
import {load,save,set} from '../bank-runtime/fixture.mjs';
import {record,storedId,u32,buffer} from '../bank-b4/inspect.mjs';
const append=(length)=>`${set('0xE860',length)}
CALL lexer32_clear
JP C,failed
append_loop:
${load('0xE860')}
LD A,H
OR L
OR D
OR E
JR Z,append_done
LD A,H
OR L
DEC HL
JR NZ,append_decremented
DEC DE
append_decremented:
${save('0xE860')}
LD A,120
CALL lexer32_append
JP C,failed
JR append_loop
append_done:
NOP`;
for(const length of [0,1,255,256,257,4095,4096,4097,65537])test(`finished lexer PV keeps ${length} bytes and owns its buffer`,()=>{
 const f=fixture('',`${append(length)}
${load('CC32_LEX_WRITE_BUFFER')}
${save('0xE850')}
CALL lexer32_pv
JP C,failed
${save('0xE854')}
CALL lexer32_clear
JP C,failed
LD A,121
CALL lexer32_append
JP C,failed
CALL lexer32_pv
JP C,failed
${save('0xE858')}
live:
NOP
${load('0xE854')}
CALL sv32_release
JP C,failed
${load('0xE858')}
CALL sv32_release
JP C,failed`,{maxTstates:500_000_000});
 f.machine.advance(500_000_000,m=>!m.cpu.getState().queueDepth&&m.cpu.getState().registers.pc===f.symbols.LIVE);
 assert.equal(f.machine.done,false);const a=record(f,'V32_NAMESPACE',storedId(f,0xE854)),b=record(f,'V32_NAMESPACE',storedId(f,0xE858));
 assert.equal(a[0],2);assert.equal(u32(a,16),length);assert.equal(u32(a,4),1);assert.equal(u32(b,16),1);assert.notEqual(u32(a,8),u32(b,8));
 const bytes=buffer(f,u32(a,8));assert.ok(bytes.length>=length);assert.ok(bytes.slice(0,length).every(x=>x===120));assert.equal(buffer(f,u32(b,8))[0],121);
 if(length>256)assert.equal(u32(a,8),storedId(f,0xE850));run(f);
});
test('failed PV publication keeps the long scratch buffer owned until compiler cleanup',()=>{
 const f=fixture('',`${append(257)}
${set('V32_NAMESPACE+4',0)}
CALL lexer32_pv
JP NC,unexpected
CP MM_E_ID_EXHAUSTED
JP NZ,failed
JR done
unexpected:
LD A,255
JP failed
done:
NOP`);run(f);
});
