import assert from 'node:assert/strict';
import {execFileSync} from 'node:child_process';
import {kernelFixture as allocatorFixture} from '../bank-b4/kernel-fixture.mjs';
import {word} from '../bank-b4/fixture.mjs';

// These are prepared OP tests, not Perl-source parsing. The driver below
// creates all units, values, OPs and contexts by executing Z80 instructions.
// All runtime probes use the production image and resident bank gate. Narrow
// component tests keep their separate contiguous-ROM and linked-ROM coverage.
const options={pages:128,maxTstates:100_000_000};
const load=p=>`LD HL,(${p})\nLD DE,(${p}+2)`;
const save=p=>`LD (${p}),HL\nLD (${p}+2),DE`;
const set=(p,v)=>`LD HL,${v%65536}\nLD (${p}),HL\nLD HL,${Math.floor(v/65536)}\nLD (${p}+2),HL`;
// Minimal allocation setup remains useful for deliberate constructor failures.
const initialize=pages=>`LD HL,${pages}\nCALL mm_init\nCALL mm_small_init\nCALL buf_init\nCALL vec_init\nCALL sv32_init\nCALL unit32_init\nCALL exec32_init`;
const init=initialize(128);
const finish=`XOR A\nOUT (0xF2),A\nHALT\nfailed:\nOUT (0xF2),A\nHALT`;
function value(v){
  if(v===null)return 'CALL sv32_new';
  if(typeof v==='number')return `LD BC,${v&65535}\nCALL sv32_make_iv`;
  const length=v.length,ranges=typeof v==='string'?[...v].map((c,i)=>[i,1,c.charCodeAt(0)]):[[0,length,v.byte],...(v.tailByte===undefined?[]:[[length-1,1,v.tailByte]])];
  return `LD HL,${length%65536}\nLD DE,${Math.floor(length/65536)}\nCALL buf_new\nJP C,failed\n${save('0xE81C')}\n${save('BF_DST_ID')}
${ranges.map(([start,count,byte])=>`${set('BF_DST_POS',start)}\n${set('BF_COUNT',count)}\nLD A,${byte}\nLD (BF_FILL),A\nCALL buf_fill\nJP C,failed`).join('\n')}
${load('0xE81C')}\nCALL sv32_make_pv\nJP C,failed\n${save('0xE818')}\n${load('0xE81C')}\nCALL buf_release\nJP C,failed\n${load('0xE818')}`;
}
const literals=values=>values.map((v,i)=>`${value(v)}\nJP C,failed\n${save('0xE818')}\n${save('U32_VALUE')}
${load('0xE800')}\nCALL unit32_constant\nJP C,failed\n${save('probe_literals+'+i*4)}\nCALL sv32_release\nJP C,failed
${load('0xE818')}\nCALL sv32_release\nJP C,failed`).join('\n');
const writeId=at=>`LD BC,(${at})\nLD DE,(${at}+2)\nLD (HL),C\nINC HL\nLD (HL),B\nINC HL\nLD (HL),E\nINC HL\nLD (HL),D`;
function ops(rows){
  if(!rows.length||rows.length>256)throw Error('Prepared OP fixture needs 1..256 rows');
  return `LD BC,${rows.length}\nLD IY,probe_ops
factory_allocate:\nPUSH BC\n${load('0xE800')}\nCALL unit32_new_op\nPOP BC\nJP C,failed
LD (IY+0),L\nLD (IY+1),H\nLD (IY+2),E\nLD (IY+3),D\nLD DE,4\nADD IY,DE\nDEC BC\nLD A,B\nOR C\nJP NZ,factory_allocate
LD BC,${rows.length}\nLD IX,probe_ops\nLD IY,factory_rows
factory_connect:\nPUSH BC\nLD L,(IX+0)\nLD H,(IX+1)\nLD E,(IX+2)\nLD D,(IX+3)\nCALL op32_view\nJP C,failed\nLD (0xE840),HL
EX DE,HL\nPUSH IY\nPOP HL\nLD BC,4\nLDIR
LD L,(IY+10)\nLD H,(IY+11)\nLD A,H\nOR L\nJP Z,factory_operand\nLD BC,4\nLDIR
factory_operand:\nLD HL,(0xE840)\nLD DE,16\nADD HL,DE\nEX DE,HL
LD L,(IY+8)\nLD H,(IY+9)\nLD A,H\nOR L\nJP NZ,factory_operand_ready
PUSH IY\nPOP HL\nLD BC,4\nADD HL,BC
factory_operand_ready:\nLD BC,4\nLDIR\nLD DE,12\nADD IY,DE\nLD DE,4\nADD IX,DE\nPOP BC\nDEC BC\nLD A,B\nOR C\nJP NZ,factory_connect
JP factory_done
factory_rows:
${rows.map((r,i)=>`DW ${r.kind},${r.flags??0},${(r.operand??0)%65536},${Math.floor((r.operand??0)/65536)},${r.literal!==undefined?'probe_literals+'+r.literal*4:r.binding!==undefined?'probe_bindings+'+r.binding*4:r.jump!==undefined?'probe_ops+'+r.jump*4:0},${r.next===null||i===rows.length-1&&r.next===undefined?0:'probe_ops+'+(r.next??i+1)*4}`).join('\n')}
factory_done:
${load('0xE800')}\nCALL unit32_view\nLD DE,32\nADD HL,DE\n${writeId('probe_ops')}`;
}
const bindings=rows=>rows.map((b,i)=>`${value(b.name)}\nJP C,failed\n${save('0xE818')}\nCALL sv32_view\nCALL sv32_payload_id\n${save('B32_NAME')}
${set('B32_SCOPE',b.scope??0)}\n${set('B32_FUNCTION',b.function??0)}\nLD A,${b.flags??0}\nLD (B32_FLAGS),A
${load('0xE800')}\nCALL binding32_new\nJP C,failed\n${save('probe_bindings+'+i*4)}\n${load('0xE818')}\nCALL sv32_release\nJP C,failed`).join('\n');
const constant=literal=>({kind:1,literal});
const output=[{kind:2,operand:1},{kind:29},{kind:24}];
const perl=source=>execFileSync('build/m0/reference/perl-5.44.0/perl',['-Ibuild/m0/reference/perl-5.44.0/lib','-e',source],{encoding:'utf8'});
// Executable OPs need ordinary globals and standard IO, including destructor
// shutdown. Literal/binding/OP ID tables belong to the driver RAM itself.
function program(values,rows,{before='',after='',highIds=false,opSlots=rows.length,bindingRows=[],bindingStart=1,beforeContext='',...settings}={}){
  if(!Number.isInteger(opSlots)||opSlots<rows.length||opSlots>256)throw Error('Invalid OP table capacity');
  const f=allocatorFixture(`${initialize(settings.pages??options.pages)}\n${highIds?set('O32_NAMESPACE+4',0x80010000)+'\n'+set('V32_NAMESPACE+4',0x10000):''}
CALL global32_new\nJP C,failed\n${save('M32_GLOBAL')}\nCALL hv32_new\nJP C,failed\n${save('M32_STASH')}\nCALL io47_initialize\nJP C,failed\nCALL unit32_new\nJP C,failed\n${save('0xE800')}\n${literals(values)}\n${set('B32_NAMESPACE+4',bindingStart)}\n${bindings(bindingRows)}\n${ops(rows)}\n${beforeContext}
${load('0xE800')}\nCALL exec32_new\nJP C,failed\n${save('0xE804')}
${load('0xE800')}\nCALL unit32_release\nJP C,failed\n${before}
run_start:\nLD IX,0x1234\nLD IY,0xABCD\n${load('0xE804')}\nCALL exec32_run\nLD (0xE820),A\nLD (0xE824),IX\nLD (0xE826),IY
live:\nNOP\n${after}\n${load('0xE804')}\nCALL exec32_delete\nJP C,failed\nCALL machine32_close\nJP C,failed\n${finish}\nprobe_work: DS 160\nprobe_literals: DS ${values.length*4}\nprobe_bindings: DS ${bindingRows.length*4}\nprobe_ops: DS ${opSlots*4}`,{...options,...settings});
  f.machine.options.traceLimit=1024;return f;
}
const run=(f,error=0)=>{f.machine.run();assert.equal(f.machine.exitCode,0,JSON.stringify(f.machine.result()));assert.equal(f.memory.read(0xE820),error);assert.equal(word(f.memory,f.symbols.MM_FREE_COUNT),f.memory.profile.ranges.find(r=>r.kind==='ram').count-17);assert.equal(f.memory.mapping[12],12);assert.equal(word(f.memory,0xE824),0x1234);assert.equal(word(f.memory,0xE826),0xabcd);};


export {options,load,save,set,init,finish,value,literals,ops,bindings,constant,output,perl,program,run};
