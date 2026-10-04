import test from 'node:test';
import assert from 'node:assert/strict';
import {kernelLine,validateLocalHelper} from '../../tools/bank/link-kernel.mjs';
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
