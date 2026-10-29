import test from 'node:test';
import assert from 'node:assert/strict';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
import {inspectBankRecords,readU32,checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const put=(address,n)=>`LD HL,${n&65535}\nLD (${address}),HL\nLD HL,${Math.floor(n/65536)}\nLD (${address}+2),HL\n`;
function fixture(bytes,flag,operation,{prefix=0,maxTstates=80000000}={}){
 const length=prefix+bytes.length;
 const init=`LD HL,128\nCALL mm_init\nCALL mm_small_init\nCALL buf_init\nCALL vec_init\nCALL sv32_init\nCALL unit32_init\nCALL exec32_init\nCALL compile32_init\nLD HL,${length&65535}\nLD DE,${Math.floor(length/65536)}\nCALL buf_new\nJP C,failed\nLD (0xEA00),HL\nLD (0xEA02),DE\nLD (BF_DST_ID),HL\nLD (BF_DST_ID+2),DE\n${put('BF_DST_POS',0)}${put('BF_COUNT',length)}LD A,65\nLD (BF_FILL),A\nCALL buf_fill\nJP C,failed\n`;
 const write=bytes.map((b,i)=>`${put('BF_POS',prefix+i)}LD HL,(0xEA00)\nLD DE,(0xEA02)\nCALL buf_page\nJP C,failed\nCALL byte32_map\nLD (HL),${b}\n`).join('');
 const body=`${init}${write}LD HL,(0xEA00)\nLD DE,(0xEA02)\nCALL sv32_make_pv\nJP C,failed\nLD (0xEA04),HL\nLD (0xEA06),DE\n${flag?'CALL unicode51_set_utf8\n':''}${operation}\nLD (0xEA08),HL\nLD (0xEA0A),DE\nXOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A\nHALT`;
 const f=kernelFixture(body,{pages:128,maxTstates});f.machine.run();return f;
}
function result(f){return readU32(f.memory.peekCpu(0xea08,4));}
function scalar(f,id){const v=inspectBankRecords(f.memory,f.symbols),s=v.get('V32',id);return {utf8:!!(s[3]&2),bytes:Buffer.from(v.buffer(readU32(s,8)).slice(readU32(s,12),readU32(s,12)+readU32(s,16)))};}
for(const [name,bytes,flag,count]of[
 ['byte-e9',[233],false,1],['encoded-e9',[195,169],true,1],['encoded-as-bytes',[195,169],false,2],['nul',[0],true,1],['supplementary',[240,159,152,128],true,1],['extended',[248,136,128,128,128],true,1],['empty',[],true,0],
])test('M51 kernel length '+name,()=>{const f=fixture(bytes,flag,'CALL unicode51_length\nJP C,failed');assert.equal(f.machine.exitCode,0);assert.equal(result(f),count);});
for(const prefix of [4095,65535])test('M51 kernel character crosses byte '+prefix,()=>{const f=fixture([240,159,152,128],true,`CALL unicode51_length\nJP C,failed`,{prefix});assert.equal(f.machine.exitCode,0);assert.equal(result(f),prefix+1);});
for(const [name,bytes,flag,operation,expected,expectedFlag]of[
 ['upgrade-latin1',[65,233,255,0],false,'unicode51_upgrade',[65,195,169,195,191,0],true],
 ['upgrade-ascii',[65],false,'unicode51_upgrade',[65],true],
 ['downgrade-latin1',[195,169],true,'unicode51_downgrade',[233],false],
 ['clone-preserves-utf8',[196,128],true,'sv32_clone',[196,128],true],
])test('M51 kernel '+name,()=>{const f=fixture(bytes,flag,`CALL ${operation}\nJP C,failed`);assert.equal(f.machine.exitCode,0);assert.deepEqual(scalar(f,result(f)),{utf8:expectedFlag,bytes:Buffer.from(expected)});});
for(const bytes of [[128],[192,128],[226,130],[240,128,128,128]])test('M51 kernel invalid '+bytes.join('-'),()=>{const f=fixture(bytes,true,'CALL unicode51_length\nJP C,failed');assert.equal(f.machine.exitCode,59);});
test('M51 failed downgrade leaves input unchanged',()=>{const f=fixture([196,128],true,'CALL unicode51_downgrade\nJP C,failed');assert.equal(f.machine.exitCode,59);assert.deepEqual(scalar(f,readU32(f.memory.peekCpu(0xea04,4))),{utf8:true,bytes:Buffer.from([196,128])});});
