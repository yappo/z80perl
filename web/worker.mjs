import {ExecutionSession} from './session.mjs';
import {inspectOp} from './op-inspection.mjs';
let metadata,imageText,session=null,job=0,turnToken=0,lastUpdate=0,view={};
// A posted task yields to commands without the nested timer's minimum delay.
// Tokens invalidate already queued turns on pause, reset and job replacement.
const turns=new MessageChannel();
const cancel=()=>{turnToken++;};
const schedule=()=>turns.port2.postMessage(++turnToken);
turns.port1.onmessage=({data})=>{if(data===turnToken)pump();};
const send=(type,extra={})=>postMessage({type,job,...extra});
function snapshot(){send('snapshot',{result:session.observe({...view,followOp:view.unitId==null})});lastUpdate=performance.now();}
function pump(){
  if(session?.status!=='running')return;
  // Keep each turn bounded by both emulated clocks and host time. Commands
  // are received between turns; step/boundary modes stop after their event.
  const started=performance.now();
  for(let slices=0;slices<4&&session.status==='running';slices++){
    session.advance();
    if(performance.now()-started>=16)break;
  }
  if(session.status!=='running'||performance.now()-lastUpdate>=200)snapshot();
  if(session.status==='running')schedule();
}
onmessage=async({data})=>{
  const ticket=data.job;
  try{
    if(data.type==='init'){
      const [meta,image]=await Promise.all([fetch('./runtime.json'),fetch('./image.json')]);
      if(!meta.ok||!image.ok)throw Error('Build metadata/image could not be loaded');
      metadata=await meta.json();imageText=await image.text();
      // Validate configuration and content before enabling execution controls.
      await ExecutionSession.create(metadata,imageText,[{name:'case.pl',bytes:new Uint8Array()}]);
      send('ready',{metadata});return;
    }
    if(!metadata||!imageText)throw Error('Runtime is not ready');
    if(data.type==='new'||data.type==='restore'){
      cancel();job=data.job;session=null;view={};
      const created=data.type==='restore'?await ExecutionSession.restore(metadata,imageText,data.saved):
        await ExecutionSession.create(metadata,imageText,data.sources,{maxTstates:data.maxTstates,ramPages:data.ramPages,storageBytes:data.storageBytes,storageReadOnly:data.storageReadOnly,stdinBytes:data.stdinBytes});
      if(job!==ticket)return;
      session=created;
      if(data.type==='restore')send('restored',{sources:session.inputs.map(i=>({name:i.name,kind:i.kind,bytes:i.bytes})),ramPages:session.options.ramPages,maxTstates:session.options.maxTstates,storageBytes:session.machine.storage.bytes.slice(),storageReadOnly:session.machine.storage.readOnly,stdinBytes:session.machine.stdin.bytes.slice()});
      else session.start(data.mode);
      snapshot();schedule();return;
    }
    if(data.job!==job||!session)return;
    if(data.type==='inspect-op'){
      // An incomplete record during compilation should only affect this tip.
      let detail=null;
      try{detail=inspectOp(session,data.op,data.tstates);}catch{}
      send('op-detail',{ticket:data.ticket,detail});
    }
    else if(data.type==='resume'){cancel();view={...view,unitId:null,...data.view};session.start(data.mode);snapshot();schedule();}
    else if(data.type==='pause'){cancel();session.pause();snapshot();}
    else if(data.type==='stop'){cancel();session.stop();snapshot();}
    else if(data.type==='reset'){cancel();session.reset();view={};snapshot();}
    else if(data.type==='view'){view=data.view??{};snapshot();}
    else if(data.type==='save'){const saved=await session.save();if(job===ticket)send('saved',{saved});}
    else if(data.type==='storage-export'){if(session.status==='running')throw Error('Pause before exporting storage');send('storage-exported',{bytes:session.machine.storage.bytes.slice()});}
  }catch(error){cancel();session?.pause();if(ticket===undefined||ticket===job)send('error',{message:String(error.message??error),status:session?.status??'error'});}
};
