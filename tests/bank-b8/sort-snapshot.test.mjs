import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {createHash} from 'node:crypto';
import {ExecutionSession} from '../../build/bank/tools.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {measureCapacity} from '../../tools/bank/capacity.mjs';
import {perl} from '../bank-runtime/fixture.mjs';
const imageText=fs.readFileSync(process.env.BANK_IMAGE_PATH??'build/bank/runtime/image.json','utf8'),image=JSON.parse(imageText);
const metadata={version:1,machine:'perl-computer',abi:image.abi,imageSha256:createHash('sha256').update(imageText).digest('hex'),perl:'5.44.0'};
const run=(a,mode='run')=>{a.start(mode);while(a.status==='running')a.advance();};
test('two suspended Perl sorts retain owners and resume the exact CPU and memory state',async()=>{
 const source='my @x=(3,1,2);print sort {my @r=sort {print "$a:$b,";return $a<=>$b} (6,4,5);print @r;return $a<=>$b} @x;';
 const a=await ExecutionSession.create(metadata,imageText,[{name:'case.pl',bytes:Buffer.from(source)}],{maxTstates:150_000_000,sliceTstates:100_000});
 let suspended=false;
 for(let i=0;i<500&&!a.machine.done;i++){
  run(a,'op');
  if(a.observe().execution?.sorts?.filter(s=>!s.partial&&s.continuation>0).length===2){suspended=true;break;}
 }
 assert(suspended,'Both sort states must be published while their comparators are suspended');
 run(a,'boundary');
 assert.deepEqual(checkBankOwnership(a.memory,image.kernel.symbols,{machineRoots:true}).problems,[]);
 const capacity=measureCapacity(a.memory,image.kernel.symbols);
 assert.equal(capacity.logical.vectorRoles['sort continuation'].length,2);
 assert.equal(capacity.logical.vectorRoles['sort merge stack'].length,2);
 const saved=await a.save(),b=await ExecutionSession.restore(metadata,imageText,saved);
 run(a);run(b);
 assert.equal(a.status,'normal');assert.equal(a.observe().stdout,perl(source));
 assert.deepEqual(b.machine.result(),a.machine.result());
 assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());
 assert.deepEqual(checkBankOwnership(b.memory,image.kernel.symbols,{machineRoots:true}).problems,[]);
});
