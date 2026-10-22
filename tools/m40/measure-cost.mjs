// Compare approved M39 and M40 without changing either CPU or clock settings.
import fs from 'node:fs';
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
import {PerlComputer,loadBankImage,ByteInput,encodeSources} from '../../build/bank/tools.mjs';
const baseline=process.argv[2],candidate=process.argv[3]??'build/bank/runtime/image.json';
if(!baseline)throw Error('Pass the approved M39 image path as the first argument');
const inputs=[['one','print 1;'],...['order-totals','word-counts','object-ledger'].map(n=>[n,fs.readFileSync(`tools/m39/workloads/${n}.pl`,'utf8')])];
const results=[];
const prior=fs.existsSync('build/m40/cost.json')?JSON.parse(fs.readFileSync('build/m40/cost.json')):[];
for(const [name,code] of inputs){
 const rows=[];
 for(const [version,file] of [['m39',baseline],['m40',candidate]]){
  const text=fs.readFileSync(file,'utf8'),image=JSON.parse(text),phases=[];
  assert.equal(image.abi,version==='m39'?48:49);
  const hash=createHash('sha256').update(text).digest('hex'),saved=prior.find(x=>x.name===name&&x.code===code)?.rows.find(x=>x.version===version&&x.imageSha256===hash);
  if(saved){rows.push(saved);continue;}
  const m=new PerlComputer({memory:loadBankImage(image,{ramPages:256}),input:new ByteInput(encodeSources([{name:'case.pl',bytes:Buffer.from(code)}])),maxTstates:500_000_000,observePhase:p=>phases.push(p)});
  m.run();const r=m.result();assert.equal(r.termination,'normal',JSON.stringify({fault:r.fault,exit:r.exitCode}));
  const p=k=>phases.find(p=>p.phase===k).tstates;
  rows.push({version,imageSha256:createHash('sha256').update(text).digest('hex'),total:r.state.tstates,parse:p(2)-p(1),run:p(4)-p(3),stdout:Buffer.from(r.stdout).toString(),stderr:Buffer.from(r.stderr).toString()});
 }
 assert.equal(rows[0].stdout,rows[1].stdout);assert.equal(rows[0].stderr,rows[1].stderr);
 results.push({name,code,rows});console.log(JSON.stringify({name,rows}));
}
fs.mkdirSync('build/m40',{recursive:true});fs.writeFileSync('build/m40/cost.json',JSON.stringify(results,null,2)+'\n');
