// Whole-program T-state comparisons. Both images use the same host runner.
// Raw results and immutable comparison images belong under ignored build/.
import fs from 'node:fs';
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
import {PerlComputer,loadBankImage,ByteInput,encodeSources} from '../../build/bank/tools.mjs';
import {reference} from './reference.mjs';

const baseline=process.argv[2],candidate=process.argv[3];
if(!baseline)throw Error('Pass the committed M40 image, then optionally the candidate image');
const output=process.env.REVIEW_OUTPUT??'build/m40-optimization/measurements';
fs.mkdirSync(output,{recursive:true});
const hash=bytes=>createHash('sha256').update(bytes).digest('hex');
const versions=[['before',baseline],...(candidate?[['after',candidate]]:[])].map(([version,file])=>{
 const bytes=fs.readFileSync(file);return {version,image:JSON.parse(bytes),imageSha256:hash(bytes)};
});
assert.equal(versions[0].imageSha256,'af03db27bed4dd36551f2a09d92a36fdb62dfb82972f42f77fbac08a7f440023');
const cases=fs.readdirSync('tools/m39/workloads').filter(n=>n.endsWith('.pl')).sort().map(n=>({name:n.slice(0,-3),group:'general',code:fs.readFileSync('tools/m39/workloads/'+n,'utf8')}));
cases.push(
 {name:'strict-module',group:'module',code:fs.readFileSync('examples/m40/strict-hints.pl','utf8'),modules:{'lib/strict.pm':fs.readFileSync('examples/m40/lib/strict.pm','utf8')}},
 {name:'eval-regex',group:'general',code:'my $sum=0; for my $i (1..8) { my $s="key:$i"; $s =~ s/key/value/; $sum += eval q{$i+1}; print $s,":"; } print $sum;'},
 {name:'large-string',group:'buffer',code:'my $s="abcd" x 18000; print length($s),":",substr($s,4094,6),":",substr($s,65534,6);'},
 {name:'numeric-conversion',group:'number',code:'my $s="1.2345";my $n=0;for(1..32){$n+=$s;}print $n,":",$s;'},
 ...[8,32,64].map(n=>({name:'declarations-'+n,group:'compiler-scaling',code:Array.from({length:n},(_,i)=>`my $v${i}=${i};`).join('\n')+`\nprint $v${n-1};`}))
);
const selected=process.env.REVIEW_CASES?.split(',');
const summaries=[];
for(const c of cases.filter(c=>!selected||selected.includes(c.name))){
 const expected=reference('review-'+c.name,c.code,c.modules);assert.equal(expected.status,0,expected.stderr);
 const inputSha256=hash(JSON.stringify({code:c.code,modules:c.modules??{}})),rows=[];
 for(const v of versions){
  const file=`${output}/${c.name}-${v.version}.json`;let r;
  if(fs.existsSync(file)){
   r=JSON.parse(fs.readFileSync(file));assert.equal(r.imageSha256,v.imageSha256);assert.equal(r.inputSha256,inputSha256);
  }else{
   const sources=[...Object.entries(c.modules??{}).map(([name,body])=>({name,kind:'module',bytes:Buffer.from(body)})),{name:'case.pl',bytes:Buffer.from(c.code)}];
   const m=new PerlComputer({memory:loadBankImage(v.image,{ramPages:256}),input:new ByteInput(encodeSources(sources)),maxTstates:1_000_000_000,traceLimit:0});
   m.run();const result=m.result();
   // Count each interval once. Nested modules/eval emit further transitions;
   // choosing only the first phase 1/2 pair would omit later compilation.
   const phaseTotals={};
   for(let i=0;i<m.phases.length;i++){
    const p=m.phases[i],end=m.phases[i+1]?.tstates??result.state.tstates;
    phaseTotals[p.phase]=(phaseTotals[p.phase]??0)+end-p.tstates;
   }
   r={name:c.name,group:c.group,version:v.version,imageSha256:v.imageSha256,inputSha256,code:c.code,modules:c.modules??{},
    termination:result.termination,exitCode:result.exitCode,stdout:Buffer.from(result.stdout).toString(),stderr:Buffer.from(result.stderr).toString(),
    total:result.state.tstates,parse:phaseTotals[1]??0,run:phaseTotals[3]??0,phaseTotals,phases:m.phases};
   fs.writeFileSync(file,JSON.stringify(r,null,2)+'\n');
  }
  assert.equal(r.termination,'normal',JSON.stringify(r));assert.equal(r.exitCode,0);assert.equal(r.stdout,expected.stdout);assert.equal(r.stderr,expected.stderr);
  rows.push(r);console.log(JSON.stringify({name:c.name,version:v.version,total:r.total,parse:r.parse,run:r.run}));
 }
 const a=rows[0],b=rows[1];summaries.push({name:c.name,group:c.group,rows,reductionPercent:b?Object.fromEntries(['total','parse','run'].map(k=>[k,100*(1-b[k]/a[k])])):null});
}
fs.writeFileSync(output+'/summary.json',JSON.stringify(summaries,null,2)+'\n');
