// Compare identical 8/16-byte helpers, called locally or through the known gate.
import fs from 'node:fs';
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
process.env.BANK_IMAGE_PATH='build/m39/final/image.json';
const {kernelFixture}=await import('../../tests/bank-b4/kernel-fixture.mjs');
const bytes=fs.readFileSync(process.env.BANK_IMAGE_PATH),image=JSON.parse(bytes);
assert.equal(createHash('sha256').update(bytes).digest('hex'),'70c76f63148370b06c344bad39d87fb2ac984cef64433543105f282fa6f1f9e2');
const results=[];
for(const [name,size]of [['U64_COPY',8],['N39_COPY_SLOT',16]]){
  const target=image.kernel.symbolPages[name],caller=image.kernel.sections[28].firstPage;
  for(const mode of ['local','bank']){
    const call=mode==='local'?'CALL local_copy':`CALL ${image.symbols.BANK_CALL_KNOWN}\nDB ${target&255},${caller&255}\nDW ${image.kernel.symbols[name]}`;
    const source=['LD A,128','OUT (0x85),A','OUT (0x87),A',`LD A,${caller&255}`,'OUT (0x84),A','INC A','OUT (0x86),A',
      'LD HL,N39_R','LD DE,data',call,'XOR A','OUT (0xF2),A','HALT',
      'local_copy:','EX DE,HL',`LD BC,${size}`,'LDIR','RET','data:',
      `DB ${Array.from({length:size},(_,i)=>i+1).join(',')}`].join('\n');
    const f=kernelFixture(source);
    f.machine.run();const r=f.machine.result();assert.equal(r.termination,'normal');assert.equal(r.exitCode,0);
    assert.deepEqual([...f.memory.peekCpu(f.symbols.N39_R,size)],Array.from({length:size},(_,i)=>i+1));
    assert.equal(f.memory.mapping[2],caller);assert.equal(f.memory.mapping[3],caller+1);
    results.push({name,size,mode,tstates:r.state.tstates,bankWrites:r.bankWrites});
  }
}
fs.mkdirSync('build/m39/boundary-profile',{recursive:true});
fs.writeFileSync('build/m39/boundary-profile/bank-copy.json',JSON.stringify(results,null,2)+'\n');
console.log(JSON.stringify(results));
