import {PerlComputer} from './perl-computer.mjs';
import {CURRENT_BANK_ABI,loadBankImage} from './bank-image.mjs';
import {ByteInput,encodeSources} from './byte-input.mjs';
import {StorageDevice} from './storage-device.mjs';
import {StandardInput} from './standard-input.mjs';
import {observeBank,u32,createDisplayReader} from './bank-observation.mjs';

export const SESSION_VERSION=1;
export const SNAPSHOT_VERSION=2;
export const DEFAULT_TSTATES=1_000_000_000;
const internal=Symbol('verified runtime');
const equalBytes=(a,b)=>a.length===b.length&&a.every((n,i)=>n===b[i]);
const integer=(v,max=Number.MAX_SAFE_INTEGER,min=0)=>Number.isSafeInteger(v)&&v>=min&&v<=max;
export async function sha256(bytes){return [...new Uint8Array(await crypto.subtle.digest('SHA-256',typeof bytes==='string'?new TextEncoder().encode(bytes):bytes))].map(b=>b.toString(16).padStart(2,'0')).join('');}
export function snapshotBoundary(machine){
  const c=machine.cpu.getState();
  const reason=machine.done||machine.exitCode!==null?'終了した機械は保存できません':c.halted?'HALT中は保存できません':
    c.iff1||c.iff2||c.pendingNmi||c.pendingInt?'割り込みが有効または保留中です':
    c.queueDepth?'命令の途中です。命令境界まで進めると保存できます':
    machine.options.readIo?'保存に対応していない外部装置です':null;
  return {available:reason===null,reason,queueDepth:c.queueDepth};
}

async function prepare(metadata,imageText,sources,options){
  if(metadata?.version!==SESSION_VERSION||metadata.machine!=='perl-computer'||metadata.abi!==CURRENT_BANK_ABI||typeof imageText!=='string')throw Error('Unsupported machine/metadata/ABI');
  if(await sha256(imageText)!==metadata.imageSha256)throw Error('Runtime image SHA-256 mismatch');
  const image=JSON.parse(imageText);
  if(!image.kernel||image.kernel.minimumRamPages!==17||image.abi!==metadata.abi)throw Error('Unsupported runtime configuration');
  // Symbol addresses belong to the verified image. Read-only tables allow the
  // display to reuse its sorted address index without hiding later mutations.
  if(image.symbols)Object.freeze(image.symbols);
  for(const section of image.kernel.sections??[])if(section.codeSymbols)Object.freeze(section.codeSymbols);
  const ramPages=options.ramPages??256,maxTstates=options.maxTstates??DEFAULT_TSTATES,sliceTstates=options.sliceTstates??25000,traceLimit=options.traceLimit??4096;
  if(!integer(ramPages,32768,17))throw Error('Installed RAM must be 17..32768 pages; 17 is the structural minimum, not program capacity');
  if(!integer(maxTstates,Number.MAX_SAFE_INTEGER,1)||!integer(sliceTstates,1_000_000,1)||!integer(traceLimit,1_000_000))throw Error('Invalid execution/observation budget');
  const memory=loadBankImage(image,{ramPages});
  if(!Array.isArray(sources)||!sources.length)throw Error('At least one named byte source is required');
  let end=0;const inputs=[];
  for(const source of sources)if(!['run','module'].includes(source?.kind??'run'))throw Error('Unknown source kind');
  const ordered=[...sources.filter(s=>s.kind==='module'),...sources.filter(s=>s.kind!=='module')];
  for(const [index,source] of ordered.entries()){
    if(typeof source?.name!=='string'||!(source.bytes instanceof Uint8Array))throw Error('Source requires a name and Uint8Array');
    const bytes=source.bytes.slice(),nameBytes=new TextEncoder().encode(source.name);
    if(nameBytes.length>0xffffffff||bytes.length>0xffffffff)throw Error('Source length exceeds u32');
    const kind=source.kind??'run';
    end+=9+nameBytes.length+bytes.length;
    inputs.push({index,kind,name:source.name,bytes,sha256:await sha256(bytes),frameEnd:end});
  }
  const storage=new StorageDevice(options.storageBytes??new Uint8Array(),{readOnly:options.storageReadOnly??false});
  const stdin=new StandardInput(options.stdinBytes??new Uint8Array());
  return {metadata:structuredClone(metadata),image,imageText,inputs,memory,storage,stdin,options:{ramPages,maxTstates,sliceTstates,traceLimit}};
}

// Shared by the standard CLI and browser worker. All source interpretation is
// done by the CPU. The source/unit association below is only a display index.
export class ExecutionSession {
  constructor(token,prepared){
    if(token!==internal)throw Error('Use ExecutionSession.create to verify the image before execution');
    Object.assign(this,prepared);this.associations=[];
    this.machine=new PerlComputer({memory:this.memory,input:new ByteInput(encodeSources(this.inputs)),storage:this.storage,stdin:this.stdin,maxTstates:this.options.maxTstates,traceLimit:this.options.traceLimit,observePhase:this.onPhase});
    this.status='ready';this.pauseReason=null;this.mode='run';this.targetTrace=0;this.targetPhase=0;
  }
  static async create(metadata,imageText,sources,options={}){return new ExecutionSession(internal,await prepare(metadata,imageText,sources,options));}
  onPhase=event=>{
    if(event.phase!==1)return;
    const m=this.machine,s=this.image.kernel.symbols;
    const unitId=u32(m.memory.peekPhysical(14,s.M32_UNIT&4095,4));
    // Returning to an outer compiler emits phase 1 too. Its input cursor may
    // already be past an inner frame: never rebind a previously seen unit.
    if(!unitId||this.associations.some(a=>a.unitId===unitId))return;
    // Match the unit's actual retained bytes, not the FIFO cursor. require
    // can compile the same registered source repeatedly without reading FIFO.
    const size=this.inputs.reduce((n,i)=>Math.max(n,i.bytes.length+new TextEncoder().encode(i.name).length),0);
    const view=createDisplayReader(m.memory,s,{maxBytes:Math.max(262144,size*4+65536),maxSteps:Math.max(8192,Math.ceil(size/4096)*20+1024)});
    const unit=view.record('U32',unitId);if(!unit)return;
    const name=view.buffer(u32(unit.bytes,28),0,size),data=view.buffer(u32(unit.bytes,24),0,size);
    if(!name||!data||name.truncated||data.truncated)return;
    const filename=new TextDecoder().decode(name.bytes);
    const input=this.inputs.findLast(i=>i.frameEnd<=m.input.position&&i.name===filename&&equalBytes(i.bytes,data.bytes));
    if(input)this.associations.push({unitId,inputIndex:input.index,sha256:input.sha256,frameEnd:input.frameEnd,tstates:event.tstates});
  };
  start(mode='run'){
    if(this.machine.done)return;
    if(!['run','compile','op','boundary','tstate','stdout-line','op-or-stdout'].includes(mode))throw Error('Unknown execution mode');
    this.mode=mode;this.pauseReason=null;this.status='running';this.targetTrace=this.machine.traceCount+1;
    this.targetPhase=this.machine.phases.filter(p=>p.phase===2).length+1;
    this.targetTstate=this.machine.cpu.getState().tstates+1;
    this.stdoutStart=this.machine.stdout.length;
  }
  reachedTarget=m=>this.mode==='op-or-stdout'?m.traceCount>=this.targetTrace || m.stdout.length>this.stdoutStart:
    this.mode==='stdout-line'?m.stdout.length>this.stdoutStart && m.stdout.at(-1)===10:
    this.mode==='compile'?m.phases.filter(p=>p.phase===2).length>=this.targetPhase:
    this.mode==='op'?m.traceCount>=this.targetTrace:this.mode==='boundary'?snapshotBoundary(m).available:
    this.mode==='tstate'?m.cpu.getState().tstates>=this.targetTstate:false;
  advance(){
    if(this.status!=='running')return;
    const eventMode=this.mode==='compile'||this.mode==='op'||this.mode==='stdout-line'||this.mode==='op-or-stdout';
    this.machine.advance(this.options.sliceTstates,
      this.mode==='run'||eventMode?undefined:this.reachedTarget,eventMode?this.reachedTarget:undefined);
    if(this.machine.done)this.status=this.machine.termination;
    else if(this.reachedTarget(this.machine)){
      this.status='paused';
      this.pauseReason=this.mode;
      if(this.mode==='op-or-stdout'){
        this.pauseReason=this.machine.stdout.length===this.stdoutStart?'op':
          this.machine.stdout.at(-1)===10?'stdout-line':'stdout-byte';
      }
    }
  }
  pause(){if(this.status==='running'){this.status='paused';this.pauseReason='manual';}}
  stop(){this.machine.stop();this.status=this.machine.termination;this.pauseReason=null;}
  reset(){this.machine.reset();this.associations=[];this.status='ready';this.pauseReason=null;this.mode='run';}
  observe(options={}){
    const m=this.machine,c=m.cpu.getState();
    return {version:SESSION_VERSION,status:this.status,mode:this.mode,pauseReason:this.pauseReason,phase:m.phase,
      tstates:c.tstates,registers:c.registers,shadowRegisters:c.shadowRegisters,snapshot:snapshotBoundary(m),
      stdout:new TextDecoder().decode(Uint8Array.from(m.stdout)),stderr:new TextDecoder().decode(Uint8Array.from(m.stderr)),stdoutBytes:[...m.stdout],stderrBytes:[...m.stderr],
      exitCode:m.exitCode,termination:m.termination,fault:m.fault,maxTstates:m.options.maxTstates,
      trace:structuredClone(m.trace),traceCount:m.traceCount,traceTruncated:m.traceCount>m.trace.length,phases:structuredClone(m.phases),
      memoryWrites:m.memoryWrites,bankWrites:m.bankWrites,ioReads:m.ioReads,cpuStackBytes:m.minSp<=65534?65534-m.minSp:0,
      storage:{capacity:m.storage.bytes.length,address:m.storage.address,error:m.storage.error,readOnly:m.storage.readOnly},
      stdin:{length:m.stdin.bytes.length,position:m.stdin.position,closed:m.stdin.closed},
      input:{position:m.input.position,length:m.input.bytes.length,sources:this.inputs.map(({bytes,...i})=>({...i,length:bytes.length})),associations:structuredClone(this.associations)},
      build:{imageSha256:this.metadata.imageSha256,abi:this.metadata.abi,perl:this.metadata.perl},
      ...observeBank(m,this.image,options)};
  }
  async save(){
    if(this.status==='running')throw Error('Pause before saving');
    const boundary=snapshotBoundary(this.machine);if(!boundary.available)throw Error(boundary.reason);
    const machine=this.machine.snapshot();
    machine.memory.pages=machine.memory.pages.map(p=>({...p,bytes:hex(p.bytes)}));
    machine.input.bytes=hex(machine.input.bytes);machine.observation.writes=[...machine.observation.writes];
    machine.storage.bytes=hex(machine.storage.bytes);machine.stdin.bytes=hex(machine.stdin.bytes);
    const payload={version:SNAPSHOT_VERSION,machineVersion:5,abi:CURRENT_BANK_ABI,imageSha256:this.metadata.imageSha256,
      notices:this.metadata.notices,options:this.options,sources:this.inputs.map(i=>({name:i.name,kind:i.kind,bytes:hex(i.bytes),sha256:i.sha256})),
      associations:structuredClone(this.associations),machine};
    const data=JSON.stringify(payload);
    return JSON.stringify({format:'z80perl-machine-snapshot',version:SNAPSHOT_VERSION,sha256:await sha256(data),data})+'\n';
  }
  static async restore(metadata,imageText,savedText){
    const envelope=JSON.parse(savedText);
    if(envelope?.format!=='z80perl-machine-snapshot'||envelope.version!==SNAPSHOT_VERSION||typeof envelope.data!=='string'||await sha256(envelope.data)!==envelope.sha256)throw Error('Invalid snapshot envelope or SHA-256');
    const p=JSON.parse(envelope.data);
    if(p.version!==SNAPSHOT_VERSION||p.machineVersion!==5||p.abi!==CURRENT_BANK_ABI||p.imageSha256!==metadata.imageSha256||!Array.isArray(p.sources))throw Error('Snapshot machine/image/ABI mismatch');
    const sources=p.sources.map(s=>({name:s.name,kind:s.kind,bytes:unhex(s.bytes)}));
    const storageBytes=unhex(p.machine?.storage?.bytes),stdinBytes=unhex(p.machine?.stdin?.bytes);
    const session=await ExecutionSession.create(metadata,imageText,sources,{...p.options,storageBytes,stdinBytes,storageReadOnly:p.machine?.storage?.readOnly});
    if(p.notices)session.metadata.notices={...p.notices,...metadata.notices};
    if(session.inputs.some((i,n)=>i.sha256!==p.sources[n].sha256))throw Error('Snapshot source hash mismatch');
    const saved=p.machine;
    validateCpu(saved?.cpu);
    if(saved.version!==5||saved.options?.maxTstates!==session.options.maxTstates||saved.options?.traceLimit!==session.options.traceLimit)throw Error('Snapshot execution configuration mismatch');
    if(JSON.stringify(saved.memory?.profile)!==JSON.stringify(session.machine.memory.profile))throw Error('Snapshot installed memory mismatch');
    if(!Array.isArray(saved.memory.pages)||saved.memory.pages.length!==session.machine.memory.profile.ranges.reduce((n,r)=>n+r.count,0))throw Error('Snapshot page count mismatch');
    saved.memory.pages=saved.memory.pages.map(p=>({...p,bytes:unhex(p.bytes,4096)}));
    for(const page of saved.memory.pages)if(page.id>=0x8000&&!equalBytes(page.bytes,session.machine.memory.peekPhysical(page.id)))throw Error('Snapshot ROM differs from the configured image');
    saved.input.bytes=unhex(saved.input.bytes);
    saved.storage.bytes=storageBytes;saved.stdin.bytes=stdinBytes;
    if(!equalBytes(saved.input.bytes,session.machine.input.bytes))throw Error('Snapshot input differs from source frames');
    validateObservation(saved.observation,saved.cpu.tstates,session.options.traceLimit);
    saved.observation.writes=new Map(saved.observation.writes);
    if(!Array.isArray(p.associations))throw Error('Invalid source/unit associations');
    const seen=new Set();
    for(const a of p.associations){const i=session.inputs[a.inputIndex];
      if(!integer(a.unitId,0xffffffff,1)||seen.has(a.unitId)||!i||i.frameEnd!==a.frameEnd||i.sha256!==a.sha256||a.frameEnd>saved.input.position||!integer(a.tstates,saved.cpu.tstates))throw Error('Invalid source/unit association');
      seen.add(a.unitId);
    }
    session.machine=PerlComputer.restore(saved);session.memory=session.machine.memory;
    session.storage=session.machine.storage;session.stdin=session.machine.stdin;
    session.machine.options.observePhase=session.onPhase;session.associations=structuredClone(p.associations);
    session.status='paused';session.pauseReason='restored';return session;
  }
}

function hex(bytes){return [...bytes].map(b=>b.toString(16).padStart(2,'0')).join('');}
function unhex(value,length=null){if(typeof value!=='string'||value.length%2||!/^[0-9a-f]*$/.test(value)||length!==null&&value.length!==length*2)throw Error('Invalid snapshot byte string');return Uint8Array.from(value.match(/../g)??[],b=>parseInt(b,16));}
function validateCpu(c){
  if(!c||!integer(c.tstates)||c.queueDepth!==0||c.iff1!==false||c.iff2!==false||c.pendingNmi!==false||c.pendingInt!==false||c.halted!==false||!integer(c.im,2)||c.pendingIntDataBus!==undefined&&!integer(c.pendingIntDataBus,255))throw Error('Invalid snapshot CPU boundary');
  for(const k of ['a','f','b','c','d','e','h','l','ix','iy','sp','pc','i','r'])if(!integer(c.registers?.[k],['ix','iy','sp','pc'].includes(k)?65535:255))throw Error('Invalid snapshot CPU register');
  for(const k of ['a','f','b','c','d','e','h','l'])if(!integer(c.shadowRegisters?.[k],255))throw Error('Invalid snapshot shadow register');
}
function validateObservation(o,tstates,traceLimit){
  if(!o)throw Error('Missing snapshot observation');
  for(const k of ['stdout','stderr'])if(!Array.isArray(o[k])||o[k].some(b=>!integer(b,255)))throw Error('Invalid snapshot output bytes');
  for(const k of ['traceLow','traceUpper','traceTop','phase'])if(!integer(o[k],255))throw Error('Invalid snapshot port latch');
  for(const k of ['traceCount','memoryWrites','bankWrites','ioReads'])if(!integer(o[k]))throw Error('Invalid snapshot counter');
  if(!integer(o.minSp,65536)||o.exitCode!==null)throw Error('Invalid snapshot termination state');
  for(const k of ['trace','io','phases']){
    if(!Array.isArray(o[k])||k!=='phases'&&o[k].length>traceLimit)throw Error('Invalid snapshot trace');
    let previous=0;for(const r of o[k]){if(!integer(r.tstates,tstates,previous))throw Error('Invalid snapshot trace time');previous=r.tstates;
      if(k==='trace'&&(!integer(r.id,0xffffffff)||!integer(r.pc,65535)||!integer(r.cpuSp,65535)))throw Error('Invalid snapshot OP trace');
      if(k==='phases'&&!integer(r.phase,255))throw Error('Invalid snapshot phase');
      if(k==='io'&&(r.kind!=='io-write'||!integer(r.address,65535)||!integer(r.port,255)||!integer(r.value,255)||!integer(r.pc,65535)||!Array.isArray(r.mapping)||r.mapping.length!==16||r.mapping.some(p=>!integer(p,65535))))throw Error('Invalid snapshot I/O trace');
    }
  }
  if(o.trace.length>o.traceCount||!Array.isArray(o.writes)||o.writes.some(r=>!Array.isArray(r)||r.length!==2||!integer(r[0],268435455)||!integer(r[1],Number.MAX_SAFE_INTEGER,1))||new Set(o.writes.map(r=>r[0])).size!==o.writes.length)throw Error('Invalid snapshot write counts');
}
