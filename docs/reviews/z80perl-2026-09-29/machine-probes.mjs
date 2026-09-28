import fs from 'node:fs';
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
import {execFileSync} from 'node:child_process';
import {image,abi,ownershipInvariant} from '../../../tests/m20/helpers.mjs';
import {runSource,inspectResult} from '../../../build/m20/tools.mjs';
import {ExecutionSession} from '../../../build/m20/session.mjs';
const base='docs/reviews/z80perl-2026-09-29/';
const broad=JSON.parse(fs.readFileSync(base+'broad-results.json'));
const result={commit:execFileSync('git',['rev-parse','HEAD'],{encoding:'utf8'}).trim(),binarySha256:createHash('sha256').update(image.binary).digest('hex'),finalOwnership:[],steps:[],resources:[],host:[]};
const short=o=>({termination:o.termination,stdout:o.stdout,stderr:o.stderr,code:o.exitCode,fault:o.fault,tstates:o.tstates,pool:o.pool,heap:{used:o.heap.used,highWater:o.heap.highWater},cpuHighWaterBytes:o.cpuHighWaterBytes});
for(const c of broad.results.filter(c=>c.z80.termination==='normal')){
 const r=runSource(c.source,{image,maxTstates:30000000});const o=inspectResult(r);
 let problem=null;try{ownershipInvariant(o,[]);}catch(e){problem=e.message;}
 result.finalOwnership.push({name:c.name,category:c.category,problem,...short(o)});
}
const names=['redeclaration-capture','loop-capture-distinct','assignment-evaluation','short-circuit-side-effects','restore-arguments-recursive','arguments-reference-escapes','array-shift-reference','hash-delete-reference','explicit-cycle-break','nested-detach','last-through-call','grep-alias-update','substr-shared-buffer','join-call-result'];
for(const name of names){
 const c=broad.results.find(c=>c.name===name);assert.ok(c.match,name);
 const s=new ExecutionSession({stage:'M20',symbols:abi,origin:image.origin,entry:image.entry},image.binary,c.source,{maxTstates:30000000});
 let n=0,problems=[];
 do{s.start('op');while(s.status==='running')s.advance();const o=s.snapshot();if(o.phase>=2){n++;try{ownershipInvariant(o,o.valueStack);}catch(e){problems.push({op:o.currentOp,message:e.message});}}}while(s.status==='paused');
 const o=s.snapshot();assert.equal(o.status,'normal',name);assert.equal(o.stdout,c.perl.stdout,name);
 result.steps.push({name,boundaries:n,problems,stdout:o.stdout,tstates:o.tstates});
}
for(const depth of [50,100]){
 const source=`{my $r=1;my $n=0;while($n<${depth}){$r=[$r];$n++;}}`;
 const o=inspectResult(runSource(source,{image,maxTstates:100000000,traceLimit:0}));
 assert.equal(o.fault,null);assert.equal(o.exitCode,depth===50?0:8);
 result.resources.push({name:'acyclic-release-'+depth,source,...short(o)});
}
const source='my @a;my $n=64;while($n){push @a,$n;$n--;}print join(",",sort {$a<=>$b} @a);';
for(const maxTstates of [20000000,150000000]){
 const o=inspectResult(runSource(source,{image,maxTstates,traceLimit:0}));
 assert.equal(o.fault,null);assert.equal(o.termination,maxTstates===20000000?'timeout':'normal');
 if(o.termination==='normal')assert.equal(o.stdout,Array.from({length:64},(_,i)=>i+1).join(','));
 result.resources.push({name:'sort64-budget-'+maxTstates,source,maxTstates,...short(o)});
}
const traceSource=broad.results.find(c=>c.name==='loop-capture-distinct').source;
let previous;
for(const traceLimit of [0,4096]){
 const r=runSource(traceSource,{image,maxTstates:30000000,traceLimit});
 const summary={name:'trace-'+traceLimit,source:traceSource,tstates:r.state.tstates,stdout:r.stdout.toString(),stderr:r.stderr.toString(),exitCode:r.exitCode,termination:r.termination,traceCount:r.traceCount,memorySha256:createHash('sha256').update(r.memory).digest('hex')};
 if(previous)for(const key of ['tstates','stdout','stderr','exitCode','termination','traceCount','memorySha256'])assert.deepEqual(summary[key],previous[key],key);
 result.host.push(summary);previous=summary;
}
fs.writeFileSync(process.argv[2]??'build/review-2026-09-29-machine-recheck.json',JSON.stringify(result,null,2)+'\n');
console.log(JSON.stringify({normalCases:result.finalOwnership.length,ownershipFailures:result.finalOwnership.filter(c=>c.problem),steppedCases:result.steps.length,boundaries:result.steps.reduce((n,c)=>n+c.boundaries,0),stepFailures:result.steps.filter(c=>c.problems.length),resources:result.resources.map(c=>({name:c.name,termination:c.termination,code:c.code,tstates:c.tstates,cpuHighWaterBytes:c.cpuHighWaterBytes})),traceCases:result.host.length},null,2));
