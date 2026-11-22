// Preserve the original module bytes; only the virtual filesystem is prepared.
import fs from 'node:fs';
import path from 'node:path';
import {createHash} from 'node:crypto';
import {ExecutionSession} from '../../build/bank/tools.mjs';
import {licensedTestFiles} from './test-media-notices.mjs';
import {formatMedia} from '../m45/media.mjs';
import {checkBankOwnership,inspectBankRecords,readU32} from '../shared/bank-inspect.mjs';
const lib='build/m0/reference/perl-5.44.0/lib';
const names=['Config.pm','Config_heavy.pl','Config_git.pl','Scalar/Util.pm','List/Util.pm','XSLoader.pm','Exporter.pm','Exporter/Heavy.pm','strict.pm','warnings.pm','warnings/register.pm','Carp.pm'];
const files=names.map(n=>({name:'lib/'+n,bytes:fs.readFileSync(path.join(n.startsWith('Config')?'build/m59/target-config/lib':lib,n))}));
const text=fs.readFileSync('build/bank/runtime/image.json','utf8'),metadata=JSON.parse(fs.readFileSync('build/bank/runtime/runtime.json'));
const code=process.env.M59_SOURCE??'use Config;print $Config{osname},":",$Config{useithreads}//"undef","\\n";';
const maxTstates=Number(process.env.M59_LIMIT??3000000000);
const a=process.env.M59_RESTORE?await ExecutionSession.restore(metadata,text,fs.readFileSync(process.env.M59_RESTORE,'utf8')):
 await ExecutionSession.create(metadata,text,[{name:'case.pl',bytes:Buffer.from(code)}],{ramPages:512,storageBytes:formatMedia(licensedTestFiles(files),{bytes:1048576}),maxTstates});
if(process.env.M59_RESTORE){
 if(a.inputs.length!==1||Buffer.from(a.inputs[0].bytes).toString()!==code)throw Error('Checkpoint source differs');
 a.options.maxTstates=maxTstates;a.machine.options.maxTstates=maxTstates;
}
a.start();let next=a.machine.cpu.getState().tstates+100000000,saved=false;
while(a.status==='running'){
 a.advance();const t=a.machine.cpu.getState().tstates;
 if(t>=next){process.stderr.write('T-state '+t+'\n');next=t+100000000;}
 if(!saved&&process.env.M59_CHECKPOINT&&t>=Number(process.env.M59_CHECKPOINT_AT??2000000000)&&a.status==='running'){
  a.pause();a.start('boundary');while(a.status==='running')a.advance();
  if(a.status==='paused'){fs.writeFileSync(process.env.M59_CHECKPOINT,await a.save());saved=true;a.start();}
 }
}
const r=a.observe();
fs.mkdirSync('build/m59',{recursive:true});
const report={image:metadata.imageSha256,code,status:r.status,exitCode:r.exitCode,tstates:r.tstates,stdout:r.stdout,stderr:r.stderr,activeOp:r.activeOp,ownership:checkBankOwnership(a.memory,a.image.kernel.symbols,{machineRoots:true}).problems,files:files.map(f=>({name:f.name,sha256:createHash('sha256').update(f.bytes).digest('hex')}))};
if(report.ownership.length){
 const v=inspectBankRecords(a.memory,a.image.kernel.symbols);
 report.unownedScalars=report.ownership.flatMap(message=>{
  const m=/^V32 (\d+): refcount \d+, counted owners 0$/.exec(message);if(!m)return [];
  const id=Number(m[1]),b=v.get('V32',id),detail={id,type:b[0],flags:b[1],bytes:[...b]};
  if(b[0]===2){const buf=readU32(b,8);detail.text=Buffer.from(v.buffer(buf)).subarray(readU32(b,12),readU32(b,12)+Math.min(readU32(b,16),160)).toString();}
  return [detail];
 });
}
fs.writeFileSync('build/m59/config.json',JSON.stringify(report,null,2)+'\n');
console.log(JSON.stringify(report,null,2));
