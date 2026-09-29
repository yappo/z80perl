import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
import {assembleFile,symbolsOf,runSource,inspectResult} from '../../build/m20/tools.mjs';
export const image=assembleFile('runtime/m20.asm'), abi=symbolsOf(image), observations=[];
export const word=(m,a)=>m[a]|m[a+1]<<8;
export function execute(name,source,{stdout='',code=0,message,line=1,compileError=false,stderr,...options}={}){
  const r=runSource(source,{image,...options}),o=inspectResult(r);
  observations.push({name,source:Buffer.from(source).toString(),stdout:o.stdout,stderr:o.stderr,code:o.exitCode,
    termination:o.termination,fault:o.fault,tstates:o.tstates,traceCount:r.traceCount,opCount:o.opCount,
    svCount:o.svCount,parserHighWaterBytes:o.parserHighWaterBytes,valueHighWaterBytes:o.valueHighWaterBytes,
    pool:o.pool,heap:o.heap,calls:o.calls,functions:o.functions,units:o.units,codes:o.codes,seeds:o.seeds,codePool:o.codePool,cpuHighWaterBytes:o.cpuHighWaterBytes,scopeHighWaterBytes:o.scopeHighWaterBytes,
    compileAllocation:o.compileAllocation,substrAliases:o.substrAliases,scopeBytes:o.scopeBytes,pads:o.pads,globals:o.globals,constantBytes:o.constantBytes,traceTruncated:o.traceTruncated,phases:o.phases});
  assert.equal(r.fault,null,name); assert.equal(r.termination,code?'abnormal':'normal',name);
  assert.equal(r.exitCode,code,name);assert.equal(r.stdout.toString(),stdout,name);
  assert.equal(r.stderr.toString(),stderr ?? (code?`${message} at case.pl line ${line}.\n`:''),name);
  assert.equal(r.state.registers.sp,abi.CPU_STACK_TOP);
  assert.deepEqual(Buffer.from(r.memory.slice(abi.SOURCE_BASE,abi.SOURCE_BASE+Math.min(Buffer.byteLength(source),4096))),Buffer.from(source).subarray(0,4096));
  if(compileError){assert.equal(r.traceCount,0);assert.ok(!r.phases.some(p=>p.phase===2));}
  if(!code){assert.equal(o.loops.depth,0);assert.equal(o.calls.depth,0);assert.equal(o.calls.padBytes,0);assert.equal(o.calls.valueFloor,abi.VALUE_BASE);assert.equal(word(r.memory,abi.VALUE_SP),abi.VALUE_BASE);assert.equal(word(r.memory,abi.SCOPE_SP),abi.SCOPE_BASE);
    ownershipInvariant(o,[]);
  }
  return {r,o};
}
export function ownershipInvariant(o,valueStack){
 const count=ids=>{const c=new Map();for(const id of ids)if(id)c.set(id,(c.get(id)??0)+1);return c;};
 const svOwners=count([...o.pads,...o.globals].map(p=>p.value.id).concat(o.argumentsId??0,(o.loops?.frames??[]).flatMap(f=>[f.savedValue,f.listId,f.extraOwner??0,f.blockResult??0]),o.calls.frames.map(f=>f.savedArguments??0),(o.aliases??[]).map(a=>a.arrayId),valueStack,o.calls.savedPads.map(p=>p.svId),o.calls.frames.map(f=>f.lastValue),o.seeds.map(p=>p.svId),o.codes.flatMap(c=>c.captures.map(p=>p.svId)),(o.arrays??[]).flatMap(a=>a.elements),(o.hashes??[]).flatMap(h=>h.entries.flatMap(e=>[e.keyId,e.valueId])),(o.hashAliases??[]).flatMap(a=>[a.hashId,a.keyId]),(o.references??[]).map(r=>r.referentId),(o.substrAliases??[]).flatMap(a=>[a.targetId,a.cacheId])));
 assert.equal(o.dynamicSVs.length,o.pool.live);
 for(const v of o.dynamicSVs){assert.equal(v.refcount,svOwners.get(v.id),`SV ${v.id} owners`);svOwners.delete(v.id);}
 assert.ok([...svOwners.keys()].every(id=>id<=256),'no dangling dynamic SV owners');
 const codeOwners=count(o.units.map(u=>u.code).concat(o.calls.frames.map(f=>f.code),o.dynamicSVs.filter(v=>v.tag===3).map(v=>v.address)));
 assert.equal(o.codes.length,o.codePool.live);
 for(const c of o.codes){assert.equal(c.refcount,codeOwners.get(c.address),`code ${c.address} owners`);codeOwners.delete(c.address);}
 assert.equal(codeOwners.size,0,'no dangling code owners');
 const bufferOwners=count(o.dynamicSVs.filter(v=>(v.tag===2||v.tag===4||v.tag===6||v.tag===9)&&v.address>=abi.HEAP_BASE&&v.address<abi.HEAP_END).map(v=>v.address));
 let used=0,live=0;for(const b of o.heap.blocks)if(b.refcount){used+=b.size;live++;assert.equal(b.refcount,o.codes.find(c=>c.address===b.payload)?.refcount??bufferOwners.get(b.payload),`heap ${b.payload} owners`);}
 assert.equal(used,o.heap.used);assert.equal(live,o.heap.live);
}
const reference=path.resolve('build/m0/reference/perl-5.44.0');
const env={...Object.fromEntries(Object.entries(process.env).filter(([k])=>!k.startsWith('PERL'))),LC_ALL:'C',LANG:'C'};
let checked=false;
export function comparePerl(name,source,expected,{integer=false,abnormal=false,stderr=''}={}){
  if(!checked){const v=spawnSync(reference+'/perl',['-I'+reference+'/lib','-e','print $^V'],{env});assert.equal(v.status,0);assert.equal(v.stdout.toString(),'v5.44.0');checked=true;}
  const dir=fs.mkdtempSync(path.resolve('build/m20/perl-'));
  // -Minteger does not shift case.pl line numbers. This pragma is reference-only.
  fs.writeFileSync(dir+'/case.pl',source);
  const r=spawnSync(reference+'/perl',['-I'+reference+'/lib',...(integer?['-Minteger']:[]),'case.pl'],{env,cwd:dir,timeout:5000});
  fs.rmSync(dir,{recursive:true});assert.equal(r.signal,null);assert.equal(r.status===0,!abnormal,name);
  assert.equal(r.stdout.toString(),expected,name);assert.equal(r.stderr.toString(),stderr,name);
  observations.push({name,kind:'Perl 5.44.0 comparison',source,integer,status:r.status,stdout:r.stdout.toString(),stderr:r.stderr.toString()});
}
export function save(name){fs.writeFileSync('build/m20/'+name+'-observations.json',JSON.stringify(observations,null,2)+'\n');}
