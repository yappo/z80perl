import fs from 'node:fs';
import zlib from 'node:zlib';
import {createHash} from 'node:crypto';
import {execFileSync} from 'node:child_process';
import {createBankMachine} from './run.mjs';
import {instrumentMachine} from './measurement.mjs';
import {checkBankOwnership} from '../shared/bank-inspect.mjs';
const hash=b=>createHash('sha256').update(b).digest('hex');
const baselinePath='docs/development/results/bank-b7/performance.json.gz';
const baseline=JSON.parse(zlib.gunzipSync(fs.readFileSync(baselinePath)));
const imageText=fs.readFileSync(process.env.BANK_IMAGE_PATH??'build/bank/runtime/image.json'),image=JSON.parse(imageText);
const output=process.argv[2]??'build/bank/b8/performance.json';
const selected=process.argv[3]?.split(','),inputs=baseline.results.filter(x=>!selected||selected.includes(x.name));
if(selected&&inputs.length!==new Set(selected).size)throw Error('Unknown input');
const results=[];
for(const original of inputs){
 if(hash(original.source)!==original.sourceSha256)throw Error('Baseline source hash mismatch');
 const perl=execFileSync('build/m0/reference/perl-5.44.0/perl',['-Ibuild/m0/reference/perl-5.44.0/lib','-e',original.source]);
 const phases=[];
 const machine=createBankMachine(image,original.source,{name:'case.pl',ramPages:256,maxTstates:20_000_000_000,traceLimit:0,
  observePhase:e=>phases.push({...e,...probe.sample()})});
 const probe=instrumentMachine(machine,image),start=performance.now();machine.run();
 const milliseconds=performance.now()-start;
 const phase=id=>phases.find(x=>x.phase===id)?.tstates;
 const oldPhase=id=>original.phases.find(x=>x.phase===id)?.tstates;
 const stdout=Buffer.from(machine.stdout),stderr=Buffer.from(machine.stderr);
 const ownership=machine.exitCode===0?checkBankOwnership(machine.memory,image.kernel.symbols,{machineRoots:true}).problems:[];
 const sample=probe.sample();
 const row={name:original.name,source:original.source,sourceBytes:original.sourceBytes,sourceSha256:original.sourceSha256,
  ...sample,wallMilliseconds:milliseconds,parseTstates:phase(2)-phase(1),runTstates:phase(4)-phase(3),
  baselineTstates:original.tstates,totalSpeedup:original.tstates/sample.tstates,
  parseSpeedup:(oldPhase(2)-oldPhase(1))/(phase(2)-phase(1)),runSpeedup:(oldPhase(4)-oldPhase(3))/(phase(4)-phase(3)),
  bankWriteReduction:original.bankWrites/sample.bankWrites,
  stdoutSha256:hash(stdout),stderrSha256:hash(stderr),fixedPerlMatch:stdout.equals(perl)&&!stderr.length,
  baselineOutputMatch:hash(stdout)===original.stdout.sha256&&hash(stderr)===original.stderr.sha256,
  exitCode:machine.exitCode,termination:machine.termination,fault:machine.fault,ownership,phases};
 results.push(row);
 fs.writeFileSync(output,JSON.stringify({version:1,imageSha256:hash(imageText),baselineImageSha256:baseline.imageSha256,
  baselineFileSha256:hash(fs.readFileSync(baselinePath)),node:process.version,ramPages:256,expectedInputs:inputs.length,
  complete:results.length===inputs.length,
  timing:'Instrumentation enabled. Elapsed time is descriptive; use controlled sequential runs for speed comparisons.',results},null,2)+'\n');
 console.log(JSON.stringify({name:row.name,tstates:row.tstates,totalSpeedup:row.totalSpeedup,parseSpeedup:row.parseSpeedup,runSpeedup:row.runSpeedup,exitCode:row.exitCode,ownership}));
 if(!row.fixedPerlMatch||!row.baselineOutputMatch||machine.termination!=='normal'||machine.fault||ownership.length){process.exitCode=1;break;}
}
