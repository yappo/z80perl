import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
import {assembleFile,symbolsOf,runSource,inspectResult} from '../../build/m11/tools.mjs';
export const image=assembleFile('runtime/m11.asm'), abi=symbolsOf(image), observations=[];
export const word=(m,a)=>m[a]|m[a+1]<<8;
export function execute(name,source,{stdout='',code=0,message,line=1,compileError=false,stderr,...options}={}){
  const r=runSource(source,{image,...options}),o=inspectResult(r);
  observations.push({name,source:Buffer.from(source).toString(),stdout:o.stdout,stderr:o.stderr,code:o.exitCode,
    termination:o.termination,fault:o.fault,tstates:o.tstates,traceCount:r.traceCount,opCount:o.opCount,
    svCount:o.svCount,parserHighWaterBytes:o.parserHighWaterBytes,valueHighWaterBytes:o.valueHighWaterBytes,
    pool:o.pool,heap:o.heap,calls:o.calls,functions:o.functions,cpuHighWaterBytes:o.cpuHighWaterBytes,scopeHighWaterBytes:o.scopeHighWaterBytes,
    scopeBytes:o.scopeBytes,pads:o.pads,globals:o.globals,constantBytes:o.constantBytes,traceTruncated:o.traceTruncated,phases:o.phases});
  assert.equal(r.fault,null,name); assert.equal(r.termination,code?'abnormal':'normal',name);
  assert.equal(r.exitCode,code,name);assert.equal(r.stdout.toString(),stdout,name);
  assert.equal(r.stderr.toString(),stderr ?? (code?`${message} at case.pl line ${line}.\n`:''),name);
  assert.equal(r.state.registers.sp,abi.CPU_STACK_TOP);
  assert.deepEqual(Buffer.from(r.memory.slice(abi.SOURCE_BASE,abi.SOURCE_BASE+Math.min(Buffer.byteLength(source),4096))),Buffer.from(source).subarray(0,4096));
  if(compileError){assert.equal(r.traceCount,0);assert.ok(!r.phases.some(p=>p.phase===2));}
  if(!code){assert.equal(o.calls.depth,0);assert.equal(o.calls.padBytes,0);assert.equal(o.calls.valueFloor,abi.VALUE_BASE);assert.equal(word(r.memory,abi.VALUE_SP),abi.VALUE_BASE);assert.equal(o.temporaries.length,0);assert.equal(word(r.memory,abi.SCOPE_SP),abi.SCOPE_BASE);
    const owners=[...o.pads,...o.globals].filter(p=>p.value.id);
    assert.equal(o.pool.live,owners.length,'all normal-run owners are bindings');
    assert.equal(o.dynamicSVs.length,o.pool.live,'pool count matches live records');
    assert.ok(o.dynamicSVs.every(v=>v.refcount===1),'normal-run SVs have one binding owner');
    assert.equal(new Set(owners.map(p=>p.value.id)).size,owners.length,'assignments copy values');
  }
  return {r,o};
}
const reference=path.resolve('build/m0/reference/perl-5.44.0');
const env={...Object.fromEntries(Object.entries(process.env).filter(([k])=>!k.startsWith('PERL'))),LC_ALL:'C',LANG:'C'};
let checked=false;
export function comparePerl(name,source,expected,{integer=false,abnormal=false,stderr=''}={}){
  if(!checked){const v=spawnSync(reference+'/perl',['-I'+reference+'/lib','-e','print $^V'],{env});assert.equal(v.status,0);assert.equal(v.stdout.toString(),'v5.44.0');checked=true;}
  const dir=fs.mkdtempSync(path.resolve('build/m11/perl-'));
  // -Minteger does not shift case.pl line numbers. This pragma is reference-only.
  fs.writeFileSync(dir+'/case.pl',source);
  const r=spawnSync(reference+'/perl',['-I'+reference+'/lib',...(integer?['-Minteger']:[]),'case.pl'],{env,cwd:dir,timeout:5000});
  fs.rmSync(dir,{recursive:true});assert.equal(r.signal,null);assert.equal(r.status===0,!abnormal,name);
  assert.equal(r.stdout.toString(),expected,name);assert.equal(r.stderr.toString(),stderr,name);
  observations.push({name,kind:'Perl 5.44.0 comparison',source,integer,status:r.status,stdout:r.stdout.toString(),stderr:r.stderr.toString()});
}
export function save(name){fs.writeFileSync('build/m11/'+name+'-observations.json',JSON.stringify(observations,null,2)+'\n');}
