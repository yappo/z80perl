// Repeatable whole-program comparison; generated measurements stay in build/.
import fs from 'node:fs';
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
import {PerlComputer,loadBankImage,ByteInput,encodeSources} from '../../build/bank/tools.mjs';
import {reference} from './reference.mjs';
const output=process.env.M39_MEASURE_OUTPUT??'build/m39/optimization-results';fs.mkdirSync(output,{recursive:true});
const images=[['before','build/m39/final/image.json'],['after',process.env.BANK_IMAGE_PATH??'build/bank/runtime/image.json']].map(([name,file])=>{const bytes=fs.readFileSync(file);return {name,image:JSON.parse(bytes),hash:createHash('sha256').update(bytes).digest('hex')};});
assert.equal(images[0].hash,'70c76f63148370b06c344bad39d87fb2ac984cef64433543105f282fa6f1f9e2');
const cases=fs.readdirSync('tools/m39/workloads').filter(f=>f.endsWith('.pl')).sort().map(f=>[f.slice(0,-3),fs.readFileSync('tools/m39/workloads/'+f,'utf8')]);
cases.push(['integer-string','my $s="12345";my $n=0;for(1..32){$n+=$s;}print $n,":",$s;'],['decimal-string','my $s="1.2345";my $n=0;for(1..32){$n+=$s;}print $n,":",$s;'],['float-loop','my $n=1.25;for(1..32){$n=$n*1.125+0.25;}print $n;'],['wide-loop','my $n=4294967296;for(1..32){$n=$n*3+1;}print $n;']);
cases.push(['changing-decimal-strings','my @s=("1.25","2.5","3.75","4.125","5.625","6.875","7.0625","8.9375");my $n=0;for my $s(@s){$n+=$s;}print $n;'],['float-output','my $n=1.25;for(1..8){print $n,":";$n+=0.125;}']);
const records=[];
for(const [name,code] of cases){
 const ref=reference('optimization-'+name,code);assert.equal(ref.status,0);
 for(const v of images){
  const file=output+'/'+name+'-'+v.name+'.json';let r;
  if(fs.existsSync(file)){r=JSON.parse(fs.readFileSync(file));assert.equal(r.hash,v.hash);assert.equal(r.code,code);}
  else{
   const phases=[];const machine=new PerlComputer({memory:loadBankImage(v.image),input:new ByteInput(encodeSources([{name:'case.pl',bytes:Buffer.from(code)}])),maxTstates:1_000_000_000,traceLimit:0,observePhase:e=>phases.push(e)});
   machine.run();const result=machine.result(),p=n=>phases.find(e=>e.phase===n)?.tstates;
   r={name,version:v.name,hash:v.hash,code,status:result.termination,stdout:Buffer.from(result.stdout).toString(),stderr:Buffer.from(result.stderr).toString(),exit:result.exitCode,total:result.state.tstates,parse:p(2)-p(1),run:p(4)-p(3),phases};
   fs.writeFileSync(file,JSON.stringify(r,null,2)+'\n');
  }
  assert.equal(r.status,'normal',JSON.stringify(r));assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);records.push(r);console.log(name,v.name,r.total,r.run);
 }
}
const summary=cases.map(([name])=>{const a=records.find(r=>r.name===name&&r.version==='before'),b=records.find(r=>r.name===name&&r.version==='after');return {name,before:a,after:b,reductionPercent:Object.fromEntries(['parse','run','total'].map(k=>[k,100*(1-b[k]/a[k])]))};});
fs.writeFileSync(output+'/summary.json',JSON.stringify(summary,null,2)+'\n');
