// Run after other benchmarks/tests stop. Alternate variants to avoid measuring
// a warm process only on one side; report individual times and their median.
import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import {pathToFileURL} from 'node:url';
import {createHash} from 'node:crypto';
// Optional base directory permits comparison with a previous optimization,
// preserving the original main-vs-current measurement as the default.
const base=process.argv[2]??'build/m53-optimization/baseline';
const runtimeOnly=process.argv.includes('--runtime-only');
const sameMachine=process.argv.includes('--same-machine');
const current=await import(pathToFileURL(path.resolve('build/bank/tools.mjs')));
// Equal bundles imported from different URLs still create different classes
// and JIT call sites. A runtime-only comparison must use the same host module.
if(runtimeOnly)assert.deepEqual(fs.readFileSync(path.join(base,'tools.mjs')),fs.readFileSync('build/bank/tools.mjs'));
const historical=await import(pathToFileURL(path.resolve(base,'tools.mjs')));
if(sameMachine){
 // ABI/ownership-inspection additions alter the bundle but do not run inside
 // PerlComputer.run. Verify both executable classes before sharing JIT sites.
 for(const name of ['PerlComputer','MemoryController','ByteInput','StorageDevice','StandardInput'])
  assert.equal(String(current[name]),String(historical[name]),name+' execution implementation differs');
 const a=new current.PerlComputer(),b=new historical.PerlComputer();
 assert.equal(String(a.cpu.constructor),String(b.cpu.constructor),'CPU implementation differs');
}
const shared=runtimeOnly||sameMachine;
const old=shared?current:historical;
const beforeText=fs.readFileSync(path.join(base,'runtime/image.json'),'utf8'),afterText=fs.readFileSync('build/bank/runtime/image.json','utf8');
const before=JSON.parse(beforeText),after=JSON.parse(afterText);
const variants=[['before',old,before],...(shared?[]:[['host-only',current,before]]),['after',current,after]];
const cases=[['print-string','print "foo\\n";','foo\n'],['hash','my %h;for(1..20){$h{"key".$_}=$_}my $n=0;for(1..20){$n += $h{"key".$_}}print $n;','210']];
if(process.argv.includes('--general')){
 // Different workloads from the same fixed corpus; obtain expected bytes
 // from the pinned Perl, rather than trusting either measured image.
 const {spawnSync}=await import('node:child_process');
 for(const name of ['checksum','status-report']){
  const code=fs.readFileSync('tools/m39/workloads/'+name+'.pl','utf8');
  const ref=spawnSync('build/m0/reference/perl-5.44.0/perl',['-e',code]);
  assert.equal(ref.status,0,String(ref.stderr));assert.equal(ref.stderr.length,0);
  cases.push([name,code,String(ref.stdout)]);
 }
}
const runs=[];
for(let repeat=0;repeat<3;repeat++)for(const [name,code,expected] of cases){
 for(const [variant,api,image] of repeat%2?[...variants].reverse():variants){
  const m=new api.PerlComputer({memory:api.loadBankImage(image,{ramPages:256}),input:new api.ByteInput(api.encodeSources([{name:'case.pl',bytes:Buffer.from(code)}])),maxTstates:400000000,traceLimit:0});
  const begin=performance.now();m.run();const wallMs=performance.now()-begin,result=m.result();
  assert.equal(result.exitCode,0);assert.equal(Buffer.from(result.stdout).toString(),expected);assert.equal(Buffer.from(result.stderr).toString(),'');
  runs.push({repeat,name,variant,wallMs,tstates:result.state.tstates});process.stderr.write(`${repeat} ${name} ${variant} ${wallMs.toFixed(0)} ms\n`);
 }
}
const median=xs=>xs.toSorted((a,b)=>a-b)[Math.floor(xs.length/2)];
const summary=cases.map(([name])=>Object.fromEntries([['name',name],...variants.map(([v])=>{const rows=runs.filter(r=>r.name===name&&r.variant===v);assert(rows.every(r=>r.tstates===rows[0].tstates));return[v,{medianMs:median(rows.map(r=>r.wallMs)),minMs:Math.min(...rows.map(r=>r.wallMs)),maxMs:Math.max(...rows.map(r=>r.wallMs)),tstates:rows[0].tstates}];})]));
if(!shared)for(const row of summary)assert.equal(row.before.tstates,row['host-only'].tstates);
console.log(JSON.stringify({node:process.version,platform:process.platform,arch:process.arch,before:createHash('sha256').update(beforeText).digest('hex'),after:createHash('sha256').update(afterText).digest('hex'),runs,summary},null,2));
