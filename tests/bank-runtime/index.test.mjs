import test from 'node:test';
import assert from 'node:assert/strict';
import {program,run,constant,output,perl,load,save,set} from './fixture.mjs';
const stdout=f=>Buffer.from(f.machine.stdout).toString();
const op=values=>[...values.map((_,i)=>constant(i)),{kind:89,operand:values.length},...output];
const literal=v=>v===null?'undef':typeof v==='number'?String(v):JSON.stringify(v);
for(const values of [
 ['abc','a'],['abc','b'],['abc','z'],['abc','abc'],['abc','abcd'],['',''],['','a'],['abc',''],
 ['abc','',2],['abc','',3],['abc','',32767],['abc','a',1],['aba','a',1],['abc','a',-1],['abc','b',-32768],
 ['abc','c',32767],['ababababac','abac'],['aaaab','aaab'],['zzzzzz','zzz',2],
 [12345,34],[null,''],[null,1],['abc',null],['abc','a',null],
])test(`INDEX follows fixed Perl for ${JSON.stringify(values)}`,()=>{
 const f=program(values,op(values));run(f);assert.equal(stdout(f),perl('print index('+values.map(literal).join(',')+');'));assert.equal(f.memory.mapping[6],6);
});

for(const length of [4095,4096,4097,32768,32769,65535,65536,65537,70001])test(`CPIR scans ${length} bytes and returns the full index without truncating the search position`,()=>{
 const values=[{length,byte:65,tailByte:90},'Z'];const f=program(values,op(values));run(f);assert.equal(stdout(f),String(length-1));assert.equal(f.memory.mapping[6],6);
});

const patches=entries=>`${load('0xE900')}\nCALL sv32_view\nCALL sv32_payload_id\n${save('BF_DST_ID')}\n${entries.map(([offset,byte])=>`${set('BF_DST_POS',offset)}\n${set('BF_COUNT',1)}\nLD A,${byte}\nLD (BF_FILL),A\nCALL buf_fill\nJP C,failed`).join('\n')}`;
for(const offset of [4094,4095,4096,65534,65535,65536])test(`a multi-byte candidate at ${offset} can cross a page or 64 KiB boundary`,()=>{
 const values=[{length:offset+3,byte:65},'ZX'];const f=program(values,op(values),{before:patches([[offset,90],[offset+1,88]])});run(f);assert.equal(stdout(f),String(offset));assert.equal(f.memory.mapping[6],6);assert.equal(f.memory.mapping[7],7);
});

test('a failed candidate near a page end advances to a later candidate without losing its position',()=>{
 const values=[{length:8200,byte:65},'ZX'];const f=program(values,op(values),{before:patches([[4095,90],[8191,90],[8192,88]])});run(f);assert.equal(stdout(f),'8191');
});

test('a needle whose prefix matches at the final byte cannot read beyond the source',()=>{
 const values=[{length:4096,byte:65,tailByte:90},'ZX'];const f=program(values,op(values));run(f);assert.equal(stdout(f),'-1');
});

test('INDEX uses the selected range and returns positions relative to a PV slice',()=>{
 const before=`${patches([[65536,90]])}\n${load('0xE804')}\nCALL exec32_view\n${set('P32_OFFSET',65535)}\n${set('P32_COUNT',3)}\n${load('0xE900')}\nCALL pv32_slice\nJP C,failed\n${save('0xE830')}\n${save('C32_VALUE')}\n${load('0xEB00')}\n${save('C32_BINDING')}
LD HL,(X32_PAD_ID)\nLD DE,(X32_PAD_ID+2)\nCALL pad32_set\nJP C,failed\n${load('0xE830')}\nCALL sv32_release\nJP C,failed\nLD HL,12\nCALL exec32_map`;
 const f=program([{length:65538,byte:65},'Z'],[{kind:3,binding:0},constant(1),{kind:89,operand:2},...output],{before,bindingRows:[{name:'$s'}]});run(f);assert.equal(stdout(f),'1');
});

test('an input with no candidate first byte scans whole pages without changing window 6',()=>{
 const values=[{length:65537,byte:65},'Z'];const f=program(values,op(values));run(f);assert.equal(stdout(f),'-1');assert.equal(f.memory.mapping[6],6);
});

for(const count of [0,1,4,256,65538])test(`invalid INDEX argument count ${count} fails before value access`,()=>{
 const f=program([],[{kind:89,operand:count}]);run(f,16);assert.equal(f.memory.mapping[6],6);
});

for(const values of [['abc','a','1'],['abc','a']])test(`INDEX restores its window after numeric string conversion or allocation failure: ${JSON.stringify(values)}`,()=>{
 const f=program(values,op(values),values.length===2?{before:set('V32_NAMESPACE+4',0xFFFFFFFF)}:{});run(f,values.length===2?7:0);if(values.length===3)assert.equal(stdout(f),"-1");assert.equal(f.memory.mapping[6],6);
});
