// Acceptance observations only. Perl parsing and execution stay in the M19 Z80 image.
import assert from 'node:assert/strict';
import {assembleFile,symbolsOf,runSource,inspectResult} from '../../build/m19/tools.mjs';
export const image=assembleFile('runtime/m19.asm'), abi=symbolsOf(image);
const s=abi;
export const regions=[
 ['header',s.IMAGE_HEADER,s.SOURCE_LENGTH+2], ['runtime',s.BOOT,s.RUNTIME_END],
 ['extensions',s.M19_EXTENSION_START,s.M19_EXTENSION_END], ['frontend',s.M2_BOOT,s.M2_CODE_END], ['tables',s.POOL_BASE,s.M14_TABLE_REGION_END], ['compile-extensions',s.M19_COMPILE_EXTENSION_START,s.M19_COMPILE_EXTENSION_END], ['loop-code',s.M19_LOOP_CODE_START,s.M19_LOOP_CODE_END], ['loop-state',s.M16_STATE_BASE,s.M16_STATE_END], ['loop-frames',s.LOOP_BASE,s.LOOP_END],
 ...['SOURCE','CONST','OP','NAME','PAD','GLOBAL','SV','PARSER','VALUE'].map(n=>[n.toLowerCase(),s[n+'_BASE'],s[n+'_END']]),
 ['runtime-state',s.VALUE_SP,s.STATE_END],['lexer-state',s.M2_STATE_BASE,s.M2_STATE_END],
 ['scalar-state',s.M3_STATE_BASE,s.M3_STATE_END],['branch-state',s.M4_STATE_BASE,s.M4_STATE_END],
 ['diagnostic-state',s.M6_STATE_BASE,s.M6_STATE_END],
 ...['POOL','SCOPE','COMPILE_SCOPE'].map(n=>[n.toLowerCase(),s[n+'_BASE'],s[n+'_END']]),
 ['ownership-state',s.M9_STATE_BASE,s.M9_STATE_END],
 ['string-state',s.M10_STATE_BASE,s.M10_STATE_END],['sub-state',s.M11_STATE_BASE,s.M11_STATE_END],['expression-state',s.M13_STATE_BASE,s.M13_STATE_END],['array-state',s.M14_STATE_BASE,s.M14_STATE_END],['closure-state',s.M12_STATE_BASE,s.M12_STATE_END],['units',s.UNIT_BASE,s.UNIT_END],['captures',s.CAPTURE_BASE,s.CAPTURE_END],['seeds',s.SEED_BASE,s.SEED_END],['calls',s.CALL_BASE,s.CALL_END],['functions',s.FUNC_BASE,s.FUNC_END],['saved-pads',s.PAD_SAVE_BASE,s.PAD_SAVE_END],['heap',s.HEAP_BASE,s.HEAP_END],
 ['cpu-stack',s.CPU_STACK_MIN,s.CPU_STACK_TOP],
].map(([name,start,end])=>({name,start,end,capacityBytes:end-start}));
export function validateLayout(){
 const sorted=[...regions].sort((a,b)=>a.start-b.start);
 for(const [i,r] of sorted.entries()){
  assert.ok(Number.isInteger(r.start)&&r.start>=0&&r.end<=65536&&r.start<r.end,r.name);
  for(const previous of sorted.slice(0,i)){
   const overlap=previous.end>r.start;
   const pair=[previous.name,r.name]; const phased=(pair.includes('tables')&&pair.some(n=>['pool','calls','saved-pads'].includes(n)))||(pair.includes('heap')&&pair.includes('compile-extensions'));
   assert.ok(!overlap||phased,`${previous.name} overlaps ${r.name}`);
  }
 }
 for(const [name,size] of [['OP',16],['SV',8],['PAD',8],['GLOBAL',8],['NAME',8],['VALUE',2],['POOL',8]])
  assert.equal(s[name+'_CAPACITY']*size,s[name+'_END']-s[name+'_BASE'],name);
 return sorted;
}
export const observations=[];
export function execute(id,source,options={}){
 const {expected,full=false,...machineOptions}=options;
 const r=runSource(source,{image,...machineOptions}),o=inspectResult(r),w=a=>r.memory[a]|r.memory[a+1]<<8;
 assert.equal(r.fault,null,id);
 assert.equal(r.termination==='machine-fault',false,id);
 assert.deepEqual(r.memory.slice(s.SOURCE_BASE,s.SOURCE_BASE+Math.min(Buffer.byteLength(source),4096)),new Uint8Array(Buffer.from(source).subarray(0,4096)),id);
 const staticRegions=new Set(['runtime','frontend','source','extensions','loop-code']);
 const touches=regions.map(region=>{
  const addresses=[...r.writes.keys()].filter(a=>a>=region.start&&a<region.end);
  if(region.name==='tables')assert.ok(addresses.every(a=>a>=s.POOL_BASE&&a<s.PAD_SAVE_END),'runtime pool/calls overwrite compile tables');
  if(staticRegions.has(region.name))assert.equal(addresses.length,0,region.name);
  return {region:region.name,distinctWrittenBytes:addresses.length,first:addresses.length?Math.min(...addresses):null,last:addresses.length?Math.max(...addresses):null};
 });
 for(const a of r.writes.keys())assert.ok(regions.some(region=>!staticRegions.has(region.name)&&a>=region.start&&a<region.end),`unassigned write ${a.toString(16)}`);
 const compile=touches.find(t=>t.region==='compile_scope');
 const used={source:Math.min(Buffer.byteLength(source),4096),constants:o.constantBytes,ops:o.opCount*16,constantSVs:o.svCount*8,
  names:o.names.length*8,padBindings:o.pads.length*8,globalBindings:o.globals.length*8,
  lexicalValueSlots:o.pads.filter(p=>p.bound).length*8,materializedGlobalValues:o.globals.filter(g=>g.materialized).length*8,
  parser:o.parserHighWaterBytes,value:o.valueHighWaterBytes,cpu:o.cpuHighWaterBytes,
  calls:o.calls.highWaterBytes,savedPads:o.calls.padHighWaterBytes,functions:o.functions.length*8,pool:o.pool.highWater*8,heap:o.heap.highWater,scope:o.scopeHighWaterBytes,compileScope:compile.last===null?0:compile.last+1-s.COMPILE_SCOPE_BASE};
 for(const [field,region] of [['calls','calls'],['savedPads','saved-pads'],['functions','functions'],['constants','const'],['ops','op'],['constantSVs','sv'],['names','name'],['padBindings','pad'],['globalBindings','global'],['parser','parser'],['value','value'],['cpu','cpu-stack'],['pool','pool'],['heap','heap'],['scope','scope'],['compileScope','compile_scope']])
  if(used[field]!==null)assert.ok(used[field]>=0&&used[field]<=regions.find(r=>r.name===region).capacityBytes,`${id}: ${field}`);
 if(expected)for(const [k,v]of Object.entries(expected))assert.deepEqual(o[k],v,`${id}: ${k}`);
 if(o.termination==='normal'){
  assert.equal(w(s.VALUE_SP),s.VALUE_BASE,id);assert.equal(w(s.SCOPE_SP),s.SCOPE_BASE,id);
 }
 if(['normal','abnormal'].includes(o.termination))assert.equal(r.state.registers.sp,s.CPU_STACK_TOP,id);
 const phase=n=>o.phases.find(p=>p.phase===n)?.tstates;
 const entry={id,source:Buffer.from(source).toString(),sourceBytes:Buffer.byteLength(source),
  stdout:o.stdout,stderr:o.stderr,termination:o.termination,exitCode:o.exitCode,
  tstates:o.tstates,phases:o.phases,parseToBootTstates:phase(1)===undefined?null:phase(1)-phase(4),
  runToExitTstates:phase(3)===undefined||phase(2)===undefined?null:phase(3)-phase(2),
  traceLimit:machineOptions.traceLimit??4096,traceCount:o.traceCount,traceTruncated:o.traceTruncated,
  maxTstates:machineOptions.maxTstates??20_000_000,z80TraceInstructions:true,used,touches,
  ...(full?{tree:o.ops,tokens:o.tokens,reductions:o.reductions,trace:o.trace,pads:o.pads,globals:o.globals,pool:o.pool,dynamicSVs:o.dynamicSVs,heap:o.heap,calls:o.calls,functions:o.functions,units:o.units,codes:o.codes,seeds:o.seeds,codePool:o.codePool}:{} )};
 observations.push(entry);
 return {r,o,entry};
}
