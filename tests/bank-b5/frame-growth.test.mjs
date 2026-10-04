import test from 'node:test';
import assert from 'node:assert/strict';
import {fixture,call,add,pause,owners,root,release,load,save,set} from './fixture.mjs';
for(const depth of [3,300])test(`saved machine frames grow to ${depth} entries without keeping CPU calls`,()=>{
 const f=fixture(['$g=3;'],`${add}\nLD BC,${depth}\nsave_outer:\nPUSH BC\n${call('machine32_enter')}\nPOP BC\nDEC BC\nLD A,B\nOR C\nJR NZ,save_outer\nlive:\nNOP`,{maxTstates:500_000_000});
 pause(f);const v=owners(f);assert.equal(v.vector(root(f,'M32_FRAMES')).length,depth);assert.equal(v.all.get('U32').size,1);release(f);assert.ok(0xfffe-f.machine.minSp<160);console.log(JSON.stringify({depth,cpuStack:0xfffe-f.machine.minSp,tstates:f.machine.cpu.getState().tstates}));
});

test('failure to grow saved frames leaves earlier owners intact and reclaimable',()=>{
 const f=fixture(['$g=3;'],`${add}\n${load('BF_NAMESPACE+4')}\n${save('0xE810')}\n${set('BF_NAMESPACE+4',0)}\nLD BC,20\ntry_save:\nPUSH BC\nCALL machine32_enter\nPOP BC\nJR C,growth_failed\nDEC BC\nLD A,B\nOR C\nJR NZ,try_save\nLD A,99\ngrowth_failed:\nLD (0xE818),A\n${load('0xE810')}\n${save('BF_NAMESPACE+4')}\nlive:\nNOP`);
 pause(f);assert.equal(f.memory.read(0xE818),7);const v=owners(f);assert.equal(v.vector(root(f,'M32_FRAMES')).length,16);assert.equal(v.all.get('U32').size,1);release(f);
});
