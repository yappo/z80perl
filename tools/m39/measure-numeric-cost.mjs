// Compare immutable M38/M39 images using the same CPU and bus implementation.
// No firmware changes or special benchmark instructions are used.
import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
import {performance} from 'node:perf_hooks';
import {PerlComputer, loadBankImage, ByteInput, encodeSources} from '../../build/bank/tools.mjs';
import {reference} from './reference.mjs';

const out = 'build/m39/numeric-cost';
fs.mkdirSync(out, {recursive:true});
const images = [
  ['m38', 'build/m38/reproduction/image.json', '14e9777d1085f5ca8eeb986ef17de5723d70fd643ffc08653b2f65eb2b10a493'],
  ['m39', 'build/m39/final/image.json', '70c76f63148370b06c344bad39d87fb2ac984cef64433543105f282fa6f1f9e2'],
].map(([name,file,hash]) => {
  const text = fs.readFileSync(file);
  assert.equal(createHash('sha256').update(text).digest('hex'),hash);
  return {name,file,hash,image:JSON.parse(text)};
});
const n = Number(process.env.REPETITIONS || 16);
assert.ok(Number.isInteger(n) && n >= 4 && n <= 128);
const cases = [];
function simple(id,code) {cases.push({id,code,paired:true});}
function loop(id,setup,body,result,paired=true) {
  cases.push({id,setup,body,result,paired,n,
    code:`my $i=0;${setup}\nwhile($i<${n}){${body}$i++;}\nprint ${result};`});
}
simple('empty',';');
simple('print-one','print 1;');
simple('print-text','print "hello";');
simple('parse-assignments',Array.from({length:32},(_,i)=>`my $v${i}=${i+1};`).join('\n')+'print $v31;');
simple('parse-folds',Array.from({length:32},(_,i)=>`my $v${i}=(${i+1}+2)*3;`).join('\n')+'print $v31;');
loop('control','','','$i');
const small='my $a=144;my $b=12;my $x=0;';
for(const [id,body] of [
  ['copy','$x=$a;'],['add','$x=$a+$b;'],['subtract','$x=$a-$b;'],
  ['multiply','$x=$a*$b;'],['divide-exact','$x=$a/$b;'],['increment','++$a;'],
  ['decrement','--$a;'],['compare','$x=$a>$b;'],['shift','$x=$a<<2;'],
  ['bit-and','$x=$a&$b;'],['stringify','$x="".$a;'],
]) loop(id,small,body,id==='increment'||id==='decrement'?'$a':'$x');
loop('print-number',small,'print $a;','":".$i');
loop('print-string','my $a="144";','print $a;','":".$i');
loop('array-index','my @a=(11,22,33,44);my $j=2;my $x=0;','$x=$a[$j];','$x');
loop('array-count','my @a=(11,22,33,44);my $x=0;','$x=scalar @a;','$x');
loop('length','my $a="abcdefghijklmnop";my $x=0;','$x=length($a);','$x');
loop('substring','my $a="abcdefghijklmnop";my $j=2;my $x="";','$x=substr($a,$j,3);','$x');
loop('index','my $a="abcdefghijklmnop";my $x=0;','$x=index($a,"j");','$x');
loop('sub-arguments','sub f {$_[0]+$_[1]}'+small,'$x=f($a,$b);','$x');
loop('array-sum','my @a=(1,2,3,4,5,6,7,8);my $x=0;','$x=0;for my $v (@a){$x+=$v;}','$x');
loop('hash-update','my %h=(a=>0);','$h{a}++;','$h{a}');
loop('string-concat','my $a="abc";my $b="def";my $x="";','$x=$a.$b;','$x');
const wide='my $a=1000000000000;my $b=12;my $x=0;';
for(const [id,body] of [['copy','$x=$a;'],['add','$x=$a+$b;'],['multiply','$x=$a*$b;'],
  ['compare','$x=$a>$b;'],['increment','++$a;'],['stringify','$x="".$a;']]) {
  loop(`wide-${id}`,wide,body,id==='increment'?'$a':'$x',false);
}
const nv='my $a=1.5;my $b=2.25;my $x=0;';
for(const [id,body] of [['add','$x=$a+$b;'],['multiply','$x=$a*$b;'],['divide','$x=$a/$b;'],
  ['compare','$x=$a>$b;'],['stringify','$x="".$a;']]) loop(`nv-${id}`,nv,body,'$x',false);
loop('parse-integer-pv','my $a="144";my $b=12;my $x=0;','$x=$a+$b;','$x',false);
loop('parse-fraction-pv','my $a="1.5";my $b=2.25;my $x=0;','$x=$a+$b;','$x',false);
loop('converted-fraction-pv','my $raw="1.5";my $a=$raw+0;my $b=2.25;my $x=0;','$x=$a+$b;','$x',false);
loop('uv-add','my $a=18446744073709551600;my $b=3;my $x=0;','$x=$a+$b;','$x',false);
loop('overflow-add','my $a=18446744073709551615;my $b=1;my $x=0;','$x=$a+$b;','$x',false);
loop('negative-add','my $a=-144;my $b=12;my $x=0;','$x=$a+$b;','$x');
const selected=process.argv.slice(2);
for(const c of cases.filter(c=>!selected.length||selected.includes(c.id))) {
  const ref=reference(`cost-${c.id}-${n}`,c.code);
  assert.equal(ref.status,0,JSON.stringify({id:c.id,ref}));
  fs.writeFileSync(path.join(out,`${c.id}-${n}.pl`),c.code+'\n');
  for(const spec of images.filter(x=>c.paired||x.name==='m39')) {
    const destination=path.join(out,`${c.id}-${n}-${spec.name}.json`);
    if(fs.existsSync(destination)&&!process.env.RERUN) {
      const old=JSON.parse(fs.readFileSync(destination));
      assert.equal(old.hash,spec.hash);assert.equal(old.case.code,c.code);
      assert.equal(old.termination,'normal');assert.equal(old.exitCode,0);
      assert.equal(old.stdout,ref.stdout);assert.equal(old.stderr,ref.stderr);
      console.log('saved',c.id,spec.name);continue;
    }
    const samples=[];let m;
    m=new PerlComputer({memory:loadBankImage(spec.image,{ramPages:256}),
      input:new ByteInput(encodeSources([{name:'case.pl',bytes:Buffer.from(c.code)}])),
      maxTstates:500_000_000,traceLimit:20000,
      observePhase:e=>{
        const s=spec.image.kernel.symbols;
        const free=m.memory.peekCpu(s.MM_FREE_COUNT,2),next=m.memory.peekCpu(s.V32_NAMESPACE+4,4);
        samples.push({...e,memoryWrites:m.memoryWrites,bankWrites:m.bankWrites,traceCount:m.traceCount,
          freePages:free[0]+free[1]*256,nextSvId:new DataView(next.buffer,next.byteOffset,4).getUint32(0,true)});
      }});
    const started=performance.now();m.run();const wallMs=performance.now()-started;
    const r=m.result();
    const stdout=Buffer.from(r.stdout).toString(),stderr=Buffer.from(r.stderr).toString();
    const p=k=>samples.find(x=>x.phase===k);
    const phaseTstates={startup:p(0)?.tstates,input:p(1)?.tstates-p(0)?.tstates,
      parse:p(2)?.tstates-p(1)?.tstates,prepare:p(3)?.tstates-p(2)?.tstates,
      run:p(4)?.tstates-p(3)?.tstates,shutdown:r.state.tstates-p(4)?.tstates};
    const runCounts=Object.fromEntries(['memoryWrites','bankWrites','traceCount'].map(k=>[k,p(4)?.[k]-p(3)?.[k]]));
    const trace=r.trace.filter(t=>t.tstates>=p(3)?.tstates&&t.tstates<=p(4)?.tstates);
    let iteration=null;
    if(c.n){
      const times=new Map();for(const t of trace){if(!times.has(t.id))times.set(t.id,[]);times.get(t.id).push(t.tstates);}
      // The first OP in the loop condition is executed n+1 times; each
      // adjacent timestamp spans exactly one condition/body/update cycle.
      const head=[...times].find(([,ts])=>ts.length===c.n+1);
      if(head){const [id,ts]=head,cycles=ts.slice(1).map((t,i)=>t-ts[i]);
        iteration={id,cycles,mean:cycles.reduce((a,b)=>a+b,0)/cycles.length,min:Math.min(...cycles),max:Math.max(...cycles)};}
    }
    const record={case:c,image:spec.name,hash:spec.hash,abi:spec.image.abi,reference:ref,
      stdout,stderr,termination:r.termination,exitCode:r.exitCode,fault:r.fault,
      tstates:r.state.tstates,phaseTstates,runCounts,iteration,wallMs,samples,trace,
      totalCounts:{memoryWrites:r.memoryWrites,bankWrites:r.bankWrites,traceCount:r.traceCount}};
    fs.writeFileSync(destination,JSON.stringify(record,null,2)+'\n');
    assert.equal(r.termination,'normal',JSON.stringify({id:c.id,version:spec.name,stderr,fault:r.fault}));
    assert.equal(stdout,ref.stdout,c.id);assert.equal(stderr,ref.stderr,c.id);
    if(c.n)assert.ok(iteration,`Missing loop boundary: ${c.id}`);
    console.log(JSON.stringify({id:c.id,version:spec.name,total:record.tstates,...phaseTstates,iteration:iteration?.mean,wallMs:Math.round(wallMs)}));
  }
}
