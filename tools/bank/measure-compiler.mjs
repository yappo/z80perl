import fs from 'node:fs';
import {createHash} from 'node:crypto';
import {fixture,run} from '../../tests/bank-compiler/fixture.mjs';
const n=Number(process.argv[2]??200),maxTstates=800_000_000;
if(!Number.isSafeInteger(n)||n<1||n>1000)throw Error('Expected 1..1000 constant terms');
const source='print '+Array(n).fill('1').join('+')+';';
const f=fixture(source,'CALL exec32_init\nJP C,failed\nCALL compiler32_parse\nLD (0xE820),A\nJP C,failed\nlive:\nNOP',{maxTstates});
const out=process.argv[3]??`build/bank/compiler-cost-${n}.json`,points=[];
const imageSha256=createHash('sha256').update(JSON.stringify(f.image)).digest('hex');
function at(label){return m=>{const s=m.cpu.getState();return !s.queueDepth&&s.registers.pc===f.symbols[label]&&(label==='LIVE'||m.memory.mapping[2]===f.image.kernel.symbolPages[label]);};}
for(const label of ['COMPILER32_PARSE','COLLECT32_FINISH','LIVE']){
 f.machine.advance(maxTstates,at(label));const s=f.machine.cpu.getState();
 points.push({label,tstates:s.tstates,bankWrites:f.machine.bankWrites,memoryWrites:f.machine.memoryWrites,cpuStack:65534-f.machine.minSp,termination:f.machine.termination,exitCode:f.machine.exitCode});
 fs.writeFileSync(out,JSON.stringify({imageSha256,sourceBytes:source.length,sourceSha256:createHash('sha256').update(source).digest('hex'),points},null,2)+'\n');
 console.log(JSON.stringify(points.at(-1)));if(f.machine.done)break;
}
if(!f.machine.done){run(f);console.log('released all pages');}
else process.exitCode=1;
