import test from 'node:test';
import assert from 'node:assert/strict';
import {kernelFixture} from '../bank-b4/kernel-fixture.mjs';
import {init,finish,load,save,set} from '../bank-runtime/fixture.mjs';
const check=`${load('0xE830')}\nCALL unit32_execution_op\nJP C,failed`;
for(const count of [1,17,1050])test(`OP owner storage survives growth and validates changed slots (${count})`,()=>{
 const f=kernelFixture(`${init}
${set('O32_NAMESPACE+4',0x80010000)}
${set('X32_OP_STORAGE',0)}
CALL unit32_new
JP C,failed
${save('0xE800')}
${save('X32_UNIT_ID')}
CALL unit32_new_op
JP C,failed
${save('0xE830')}
${check}
LD BC,${count}
more:
PUSH BC
${load('0xE800')}
CALL unit32_new_op
POP BC
JP C,failed
${save('0xE834')}
DEC BC
LD A,B
OR C
JR NZ,more
${check}
${load('0xE834')}
CALL unit32_execution_op
JP C,failed
${load('0xE800')}
CALL unit32_view
LD DE,4
ADD HL,DE
LD DE,0xE838
LD BC,4
LDIR
${set('VC_INDEX',0)}
${set('VC_ITEM',0)}
${load('0xE838')}
CALL vec_write
JP C,failed
${load('0xE830')}
CALL unit32_execution_op
JP NC,failed_expected
LD (0xE83C),A
${load('0xE830')}
${save('VC_ITEM')}
${set('VC_INDEX',0)}
${load('0xE838')}
CALL vec_write
JP C,failed
${check}
CALL unit32_new
JP C,failed
${save('0xE840')}
${save('X32_UNIT_ID')}
CALL unit32_new_op
JP C,failed
CALL unit32_execution_op
JP C,failed
${load('0xE830')}
CALL unit32_execution_op
JP NC,failed_expected
${load('0xE800')}
${save('X32_UNIT_ID')}
${check}
${load('0xE840')}
CALL unit32_release
JP C,failed
${load('0xE800')}
CALL unit32_release
JP C,failed
${finish}
failed_expected:
LD A,255
OUT (0xF2),A
HALT`,{pages:128,maxTstates:500_000_000});
 f.machine.run();assert.equal(f.machine.exitCode,0,JSON.stringify(f.machine.result()));assert.equal(f.memory.read(0xE83C),f.symbols.MM_E_RANGE);
 assert.equal(f.memory.read(f.symbols.MM_FREE_COUNT)|(f.memory.read(f.symbols.MM_FREE_COUNT+1)<<8),111);
});
