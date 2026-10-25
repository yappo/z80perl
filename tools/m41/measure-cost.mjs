// Deterministic guest work, separated into parsing and execution. No CPU changes.
import fs from 'node:fs';
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
import {PerlComputer,loadBankImage,ByteInput,encodeSources} from '../../build/bank/tools.mjs';
const baseline=process.argv[2],candidate=process.argv[3]??'build/bank/runtime/image.json';
if(!baseline)throw Error('Pass the image committed as 1ebf848');
const versions=[['m40',baseline],['m41',candidate]].map(([version,file])=>{const bytes=fs.readFileSync(file);return {version,image:JSON.parse(bytes),imageSha256:createHash('sha256').update(bytes).digest('hex')};});
assert.equal(versions[0].imageSha256,'5d5b6fbb11ce80c3af9b0276df1263f23ed73add82c7db118baf56c211b07af5');
const inputs=[['one','print 1;'],...['order-totals','word-counts','object-ledger'].map(n=>[n,fs.readFileSync(`tools/m39/workloads/${n}.pl`,'utf8')])];
const output=process.env.M41_COST_OUTPUT??'build/m41/cost';fs.mkdirSync(output,{recursive:true});const results=[];
for(const [name,code]of inputs){const rows=[];for(const v of versions){
 const file=`${output}/${name}-${v.version}.json`;let row;
 if(fs.existsSync(file)){row=JSON.parse(fs.readFileSync(file));assert.equal(row.imageSha256,v.imageSha256);assert.equal(row.code,code);}
 else {const m=new PerlComputer({memory:loadBankImage(v.image,{ramPages:256}),input:new ByteInput(encodeSources([{name:'case.pl',bytes:Buffer.from(code)}])),maxTstates:700_000_000,traceLimit:0});m.run();const r=m.result();assert.equal(r.termination,'normal',JSON.stringify(r));const totals={};for(let i=0;i<m.phases.length;i++){const p=m.phases[i];totals[p.phase]=(totals[p.phase]??0)+(m.phases[i+1]?.tstates??r.state.tstates)-p.tstates;}
 row={name,version:v.version,imageSha256:v.imageSha256,code,total:r.state.tstates,parse:totals[1]??0,run:totals[3]??0,stdout:Buffer.from(r.stdout).toString(),stderr:Buffer.from(r.stderr).toString()};fs.writeFileSync(file,JSON.stringify(row,null,2)+'\n');}
 rows.push(row);console.log(JSON.stringify(row));}
 assert.equal(rows[0].stdout,rows[1].stdout);assert.equal(rows[0].stderr,rows[1].stderr);results.push({name,rows,increasePercent:Object.fromEntries(['total','parse','run'].map(k=>[k,100*(rows[1][k]/rows[0][k]-1)]))});}
fs.writeFileSync(output+'/summary.json',JSON.stringify(results,null,2)+'\n');
