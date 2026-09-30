import test from 'node:test';
import assert from 'node:assert/strict';
import {kernelLine} from '../../tools/bank/link-kernel.mjs';
test('kernel linker preserves quoted diagnostics and ignores their punctuation and symbol names',()=>{
 const line=' DB "Warning: unit32_view; something\\\"wrong",0 ; comment';
 const parsed=kernelLine(line);
 assert.equal(parsed.source,'DB "Warning: unit32_view; something\\\"wrong",0');
 assert.equal(parsed.code.replace(/\s+/g,' '),'DB ,0');
 assert.deepEqual(kernelLine("EX AF,AF' ; comment"),{source:"EX AF,AF'",code:"EX AF,AF'"});
 assert.deepEqual(kernelLine("DB ':', ';' ; comment"),{source:"DB ':', ';'",code:'DB    ,'});
 assert.throws(()=>kernelLine('DB "broken'),/Unterminated/);
});
