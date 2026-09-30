import assert from 'node:assert/strict';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
import {word} from '../bank-b4/fixture.mjs';
import {load,save,set,value,finish} from '../bank-runtime/fixture.mjs';
import {storedId} from '../bank-b4/inspect.mjs';
export const init='LD HL,128\nCALL mm_init\nCALL mm_small_init\nCALL buf_init\nCALL vec_init\nCALL sv32_init\nCALL unit32_init\nCALL compile32_init';
const dropSource=`${load('0xE800')}\nCALL unit32_view\nLD DE,24\nADD HL,DE\nLD B,4\nforget_source:\nLD (HL),0\nINC HL\nDJNZ forget_source\n${load('0xE810')}\nCALL buf_release\nJP C,failed`;
// Fixture data bytes are input only. Z80 allocates and fills the managed
// source buffer; no token, OP or semantic value is supplied by the host.
function inputValue(input){
 if(typeof input!=='string')return value(input);
 return `LD HL,${input.length}\nLD DE,0\nCALL buf_new\nJP C,failed\n${save('0xE81C')}\n${save('BF_DST_ID')}\n${set('BF_DST_POS',0)}\n${set('BF_COUNT',1)}\nLD IY,input_bytes\nLD BC,${input.length}\nLD A,B\nOR C\nJR Z,input_filled
input_byte:\nPUSH BC\nLD A,(IY+0)\nLD (BF_FILL),A\nCALL buf_fill\nPOP BC\nJP C,failed\nINC IY\nLD HL,(BF_DST_POS)\nINC HL\nLD (BF_DST_POS),HL\nDEC BC\nLD A,B\nOR C\nJR NZ,input_byte
input_filled:\n${load('0xE81C')}\nCALL sv32_make_pv\nJP C,failed\n${save('0xE818')}\n${load('0xE81C')}\nCALL buf_release\nJP C,failed\n${load('0xE818')}\nJR input_done\ninput_bytes:\nDB ${[...input].map(c=>c.charCodeAt(0)).join(',')||0}\ninput_done:\nNOP`;
}
export const sourceUnit=input=>`${init}\nCALL unit32_new\nJP C,failed\n${save('0xE800')}\n${inputValue(input)}\nJP C,failed\n${save('0xE818')}\nCALL sv32_view\nCALL sv32_payload_id\n${save('0xE810')}\nCALL buf_retain\nJP C,failed\n${load('0xE800')}\nCALL unit32_view\nLD DE,24\nADD HL,DE\nEX DE,HL\nLD HL,0xE810\nLD BC,4\nLDIR\n${load('0xE818')}\nCALL sv32_release\nJP C,failed\n`;
export function fixture(input,body,{beforeContext='',forget=false,maxTstates=250_000_000}={}){
 return kernelFixture(`${sourceUnit(input)}\n${beforeContext}\n${load('0xE800')}\nCALL compile32_new\nJP C,failed\n${save('0xE804')}\n${forget?dropSource:''}\n${load('0xE800')}\nCALL unit32_release\nJP C,failed\n${load('0xE804')}\nCALL compile32_view\nJP C,failed\n${body}\nLD HL,CC32_POSITION\nLD DE,0xE840\nLD BC,12\nLDIR\nLD HL,12\nCALL exec32_map\n${load('0xE804')}\nCALL compile32_delete\nJP C,failed\n${finish}`,{pages:128,maxTstates});
}
export const run=f=>{f.machine.run();assert.equal(f.machine.exitCode,0,JSON.stringify(f.machine.result()));assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),111);assert.equal(f.memory.mapping[6],6);assert.equal(f.memory.mapping[8],8);assert.equal(f.memory.mapping[12],12);};
