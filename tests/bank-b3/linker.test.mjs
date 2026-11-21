import test from 'node:test';
import assert from 'node:assert/strict';
import {canInlineRegisterInstruction,kernelLine,validateLocalHelper,relaxKernelLoops} from '../../tools/bank/link-kernel.mjs';

test('automatic call inlining accepts only ROM-independent register operations', () => {
  const owners = new Map([['KEYWORDS', 14]]);
  for (const instruction of ['ADD HL,DE','INC H','LD A,SV_TAG','EX DE,HL','SCF']) {
    assert.equal(canInlineRegisterInstruction(instruction, owners), true, instruction);
  }
  for (const instruction of [
    'LD A,(HL)','LD HL,(0x2100)','LD HL,keywords','LD HL,$','INC SP',
    'LD A,R','LD I,A',"EX AF,AF'",'IN A,(0xA5)','OUT (0xA5),A','PUSH AF','JP (IX)',
  ]) {
    assert.equal(canInlineRegisterInstruction(instruction, owners), false, instruction);
  }
});
test('kernel linker preserves quoted diagnostics and ignores their punctuation and symbol names',()=>{
 const line=' DB "Warning: unit32_view; something\\\"wrong",0 ; comment';
 const parsed=kernelLine(line);
 assert.equal(parsed.source,'DB "Warning: unit32_view; something\\\"wrong",0');
 assert.equal(parsed.code.replace(/\s+/g,' '),'DB ,0');
 assert.deepEqual(kernelLine("EX AF,AF' ; comment"),{source:"EX AF,AF'",code:"EX AF,AF'"});
 assert.deepEqual(kernelLine("DB ':', ';' ; comment"),{source:"DB ':', ';'",code:'DB    ,'});
 assert.throws(()=>kernelLine('DB "broken'),/Unterminated/);
});

test('copied record helpers cannot call or address an unselected ROM',()=>{
 const owners=new Map([['RECORD_VIEW',0],['UNIT32_VIEW',2],['UNIT32_NEW',2]]);
 const local=new Set(['UNIT32_VIEW']);
 const rows=source=>source.split('\n').map(kernelLine);
 assert.doesNotThrow(()=>validateLocalHelper('UNIT32_VIEW',rows('unit32_view:\nCALL record_view\nRET'),owners,local));
 assert.throws(()=>validateLocalHelper('UNIT32_VIEW',rows('unit32_view:\nCALL unit32_new\nRET'),owners,local),/Cross-group local helper reference/);
 assert.throws(()=>validateLocalHelper('UNIT32_VIEW',rows('unit32_view:\nLD HL,unit32_new\nRET'),owners,local),/Cross-group local helper reference/);
 assert.throws(()=>validateLocalHelper('UNIT32_VIEW',rows('unit32_view:\nJP (HL)\nRET'),owners,local),/Unsupported local helper transfer/);
 assert.throws(()=>validateLocalHelper('UNIT32_VIEW',rows('unit32_view:\nCALL record_view'),owners,local),/must end in RET/);
});

import {assembleSource,symbolsOf} from '../../build/bank/tools.mjs';
for(const [direction,padding,short] of [['back',126,true],['back',127,false],['forward',121,true],['forward',122,false]])test(`DJNZ ${direction} boundary ${padding}`,()=>{
 const bridge='DJNZ kernel_loop_test\nJP kernel_loop_test_skip\nkernel_loop_test:\nJP target\nkernel_loop_test_skip:';
 const body=direction==='back'?`target:\nDS ${padding}\n${bridge}\nHALT`:`${bridge}\nDS ${padding}\ntarget:\nHALT`;
 const image=assembleSource('ORG 0x2000\n'+body),next=relaxKernelLoops(body,image.listing,symbolsOf(image));
 assert.equal(next.includes('DJNZ target'),short);
 const after=assembleSource('ORG 0x2000\n'+next);
 if(short){const row=after.listing.find(r=>r.source==='DJNZ target');const displacement=row.bytes[1]<128?row.bytes[1]:row.bytes[1]-256;assert.equal(row.address+2+displacement,symbolsOf(after).TARGET);}
 else assert.equal(next,body);
});
