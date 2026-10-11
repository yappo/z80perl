import fs from 'node:fs';
import {cases,reference} from './reference.mjs';
import {ExecutionSession,imageText,metadata,source,run,s} from '../../tests/bank-b6/fixture.mjs';
import {checkBankOwnership} from '../shared/bank-inspect.mjs';
const results=[];
for(const [name,code,modules={}] of cases){
 const ref=reference(name,code,modules);
 const a=await ExecutionSession.create(metadata,imageText,[source(code),...Object.entries(modules).map(([name,code])=>({...source(code,name),kind:'module'}))]);
 const r=run(a);let owners;try{owners=checkBankOwnership(a.memory,s,{machineRoots:true}).problems}catch(e){owners=[e.message]}
 const record={name,reference:ref,status:r.status,stdout:r.stdout,stderr:r.stderr,exit:r.exitCode,tstates:r.tstates,owners};results.push(record);
 console.log(name,JSON.stringify(record));
}
fs.writeFileSync(process.env.M29_RESULT??'build/m29/comparison.json',JSON.stringify({imageSha256:metadata.imageSha256,results},null,2));
