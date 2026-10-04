import test from 'node:test';
import assert from 'node:assert/strict';
import {fixture,call,add,pause,owners,root,release,readU32,load,save,set} from './fixture.mjs';
// String folding still uses the private execution context; IV arithmetic now
// uses the shared Z80 primitive and deliberately does not allocate that context.
test('inner constant evaluation keeps private globals and restores a caller-supplied global input',()=>{
 const f=fixture(['$g=13;',"my $x='4'.'5';print $x;",'print ":",$g;'],`${add}\n${load('M32_GLOBAL')}\n${save('X32_GLOBAL_INPUT')}\n${call('machine32_enter')}\n${call('input32_unit')}\n${load('M32_UNIT')}\n${call('compile32_new')}\n${save('M32_COMPILER')}\n${call('compile32_view')}\nLD A,1\nCALL machine32_phase
until_fold:
${call('compiler32_step')}
${load('CC32_FOLD_CONTEXT')}
LD A,H
OR L
OR D
OR E
JR Z,until_fold
live:
NOP
${set('X32_GLOBAL_INPUT',0)}
${call('compiler32_parse')}
${call('machine32_compile_finish')}
${call('machine32_execute')}
${call('machine32_restore')}
${add}`);
 pause(f);const v=owners(f),global=root(f,'M32_GLOBAL'),compiler=v.compilers.find(c=>c.id===root(f,'M32_COMPILER')),foldId=readU32(compiler.state,f.symbols.CC32_FOLD_CONTEXT-0xc000),fold=v.contexts.find(c=>c.id===foldId);assert.ok(fold);assert.notEqual(readU32(fold.state,0x84),global);assert.equal(root(f,'X32_GLOBAL_INPUT'),global);release(f);assert.equal(Buffer.from(f.machine.stdout).toString(),'45:13');
});
