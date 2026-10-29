import fs from 'node:fs';
import {ExecutionSession,DEFAULT_TSTATES} from '../../build/bank/tools.mjs';
const args=process.argv.slice(2),sources=[],options={},imagePath='build/bank/runtime/image.json';
let report=null,restore=null,save=null,storageOut=null,mode='run';
function take(i){if(args[i+1]===undefined)throw Error('Missing value for '+args[i]);return args[i+1];}
try{
  for(let i=0;i<args.length;i++){
    const a=args[i];
    if(a==='--help'){
      console.log('Usage: node tools/bank/cli.mjs [--ram-pages N] [--max-tstates N] [--report FILE] [-e SOURCE | FILE ...]\n       [--compile | --op | --boundary | --tstate] [--save FILE] [--restore FILE]\n--storage FILE mounts a byte image; --storage-readonly prevents writes. --stdin FILE supplies execution input. --storage-out FILE exports the current medium.\nInputs are named byte sources in argument order. --module NAME=FILE registers original bytes before running inputs. -e uses case.pl. Output goes to stdout/stderr.\n--report saves read-only observation. With a pause mode, --save advances to the next supported instruction boundary.\n--restore resumes a saved machine; do not combine with sources, RAM or T-state configuration.\nDefault: 256 RAM pages, '+DEFAULT_TSTATES+' T-states.');process.exit(0);
    }else if(a==='--ram-pages'){options.ramPages=Number(take(i));i++;}
    else if(a==='--storage'){options.storageBytes=fs.readFileSync(take(i));i++;}
    else if(a==='--storage-readonly'){options.storageReadOnly=true;}
    else if(a==='--stdin'){options.stdinBytes=fs.readFileSync(take(i));i++;}
    else if(a==='--storage-out'){storageOut=take(i);i++;}
    else if(a==='--max-tstates'){options.maxTstates=Number(take(i));i++;}
    else if(a==='--report'){report=take(i);i++;}
    else if(a==='--save'){save=take(i);i++;}
    else if(a==='--restore'){restore=take(i);i++;}
    else if(['--compile','--op','--boundary','--tstate'].includes(a))mode=a.slice(2);
    else if(a==='--module'){const spec=take(i),at=spec.indexOf('=');if(at<1||at===spec.length-1)throw Error('--module expects NAME=FILE');sources.push({name:spec.slice(0,at),bytes:fs.readFileSync(spec.slice(at+1)),kind:'module'});i++;}
    else if(a==='-e'){sources.push({name:'case.pl',bytes:Buffer.from(take(i))});i++;}
    else if(a.startsWith('-'))throw Error('Unknown option: '+a);
    else sources.push({name:a,bytes:fs.readFileSync(a)});
  }
  if(restore&&(sources.length||Object.keys(options).length))throw Error('--restore cannot change source or machine configuration');
  const imageText=fs.readFileSync(imagePath,'utf8');
  const metadata=JSON.parse(fs.readFileSync('build/bank/runtime/runtime.json','utf8'));
  const session=restore?await ExecutionSession.restore(metadata,imageText,fs.readFileSync(restore,'utf8')):await ExecutionSession.create(metadata,imageText,sources,options);
  const priorOut=session.machine.stdout.length,priorErr=session.machine.stderr.length;
  session.start(mode);while(session.status==='running')session.advance();
  if(save&&session.status==='paused'&&!session.observe().snapshot.available){session.start('boundary');while(session.status==='running')session.advance();}
  process.stdout.write(Buffer.from(session.machine.stdout.slice(priorOut)));
  process.stderr.write(Buffer.from(session.machine.stderr.slice(priorErr)));
  if(report)fs.writeFileSync(report,JSON.stringify(session.observe(),null,2)+'\n');
  if(save)fs.writeFileSync(save,await session.save());
  if(storageOut)fs.writeFileSync(storageOut,session.machine.storage.bytes);
  process.exitCode=session.status==='normal'||session.status==='paused'?0:session.status==='abnormal'?(session.machine.exitCode||1):1;
}catch(error){console.error('z80perl: '+error.message);process.exitCode=1;}
