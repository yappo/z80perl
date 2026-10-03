import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {createHash} from 'node:crypto';
import {ExecutionSession} from '../../build/bank/tools.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {perl} from '../bank-runtime/fixture.mjs';
const imageText=fs.readFileSync(process.env.BANK_IMAGE_PATH??'build/bank/runtime/image.json','utf8'),image=JSON.parse(imageText);
const metadata={version:1,machine:'perl-computer',abi:image.abi,imageSha256:createHash('sha256').update(imageText).digest('hex'),perl:'5.44.0'};
const run=(a,mode='run')=>{a.start(mode);while(a.status==='running')a.advance();};
test('a parser with cached variable names survives a machine snapshot and resumes independently',async()=>{
 const source='my $alpha=1;{my $alpha=2;print "$alpha";}my @alpha=(3,4);print $alpha,@alpha;';
 const a=await ExecutionSession.create(metadata,imageText,[{name:'case.pl',bytes:Buffer.from(source)}],{maxTstates:100_000_000,sliceTstates:10_000});
 a.start('run');let cached=false;
 for(let i=0;i<10000&&a.status==='running';i++){
  a.advance();
  if(a.machine.phase===1&&[0,32,64,96].some(at=>a.memory.peekCpu(image.kernel.symbols.CC32_NAME_CACHE+at,1)[0])){cached=true;break;}
 }
 assert(cached,'At least one variable name must be cached during parsing');
 a.pause();run(a,'boundary');
 const saved=await a.save(),b=await ExecutionSession.restore(metadata,imageText,saved);
 run(a);run(b);assert.equal(a.status,'normal');assert.equal(a.observe().stdout,perl(source));
 assert.deepEqual(b.machine.result(),a.machine.result());assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());
 assert.deepEqual(checkBankOwnership(b.memory,image.kernel.symbols,{machineRoots:true}).problems,[]);
});
