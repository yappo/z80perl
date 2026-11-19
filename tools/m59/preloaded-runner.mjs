// Verification-only runner. Perl parses and executes each unchanged test file
// through require FILE. The host only supplies its path through the stdin device.
import {ExecutionSession} from '../../build/bank/tools.mjs';
export const runnerSource='use Test::More ();\nunshift @INC, ".";\nmy $test_path = <STDIN>;\nchomp $test_path;\nrequire $test_path;\n';
const u32=(m,p)=>(m.read(p)|(m.read(p+1)<<8)|(m.read(p+2)<<16)|(m.read(p+3)<<24))>>>0;
export function atRunnerInput(a){
 const root=a.associations.find(v=>a.inputs[v.inputIndex]?.name==='runner.pl');
 const s=a.image.kernel.symbols;
 return !!root&&a.memory.read(s.X32_OP)===151&&u32(a.memory,s.X32_UNIT_ID)===root.unitId;
}
export async function prepareRunner(a,{onProgress=()=>{},checkpointEvery=1000000000,onCheckpoint=()=>{}}={}){
 let next=checkpointEvery?Math.floor(a.machine.cpu.getState().tstates/checkpointEvery+1)*checkpointEvery:Infinity;
 while(!a.machine.done){
  a.start('op');
  while(a.status==='running'){
   a.advance();const t=a.machine.cpu.getState().tstates;onProgress(t);
   if(t>=next&&a.status==='running'){
    a.pause();a.start('boundary');while(a.status==='running')a.advance();
    if(a.status!=='paused')break;
    await onCheckpoint(await a.save());next=Math.floor(a.machine.cpu.getState().tstates/checkpointEvery+1)*checkpointEvery;
    a.start('op');
   }
  }
  if(a.status==='paused'&&atRunnerInput(a)){
   a.start('boundary');while(a.status==='running')a.advance();
   if(a.status!=='paused'||!atRunnerInput(a))throw Error('Runner input boundary changed');
   if(a.machine.stdin.position!==0||a.machine.stdin.bytes.length||a.machine.readLatch!==null)throw Error('Runner already consumed stdin');
   return a.save();
  }
 }
 const r=a.observe();throw Error('Runner failed before test input: '+JSON.stringify({status:r.status,tstates:r.tstates,stderr:r.stderr}));
}
export async function restoreForTest(metadata,imageText,saved,path){
 if(typeof path!=='string'||!path.length||/[\x00-\x20]/.test(path))throw Error('Invalid test path');
 const a=await ExecutionSession.restore(metadata,imageText,saved);
 if(!atRunnerInput(a)||a.machine.stdin.position!==0||a.machine.stdin.bytes.length||a.machine.readLatch!==null)throw Error('Not a prepared runner snapshot');
 // A new external input, supplied before the first READLINE, is the only
 // changed device. CPU, Perl RAM, modules and media are restored unchanged.
 a.stdin=a.machine.stdin=new a.machine.stdin.constructor(new TextEncoder().encode(path+'\n'));
 return a;
}
