// Compare host execution of the same verified Z80 image. The timed interval
// excludes image preparation, final observation and hashing. It includes the
// repeated pauses/resumes in OP mode, but not browser drawing or human delay.
import fs from 'node:fs';
import path from 'node:path';
import {pathToFileURL} from 'node:url';
import {createHash} from 'node:crypto';

const args=process.argv.slice(2),options={rounds:3};
const allowed=new Set(['before','after','image','output','rounds','source','image-sha256']);
for(let i=0;i<args.length;i+=2){
  const key=args[i]?.replace(/^--/,'');
  if(!args[i]?.startsWith('--')||!allowed.has(key)||args[i+1]===undefined)throw Error('Expected --before BUNDLE --after BUNDLE --image IMAGE --output build/REPORT.json [--rounds 1..5] [--source FILE] [--image-sha256 HASH]');
  options[key]=args[i+1];
}
for(const key of ['before','after','image','output'])if(!options[key])throw Error('Missing --'+key);
const rounds=Number(options.rounds);
if(!Number.isInteger(rounds)||rounds<1||rounds>5)throw Error('Rounds must be 1..5');
const output=path.resolve(options.output),build=path.resolve('build')+path.sep;
if(!output.startsWith(build))throw Error('Measurement output must be under build/');
const digest=value=>createHash('sha256').update(value).digest('hex');
const imageText=fs.readFileSync(options.image,'utf8'),image=JSON.parse(imageText),imageSha256=digest(imageText);
if(options['image-sha256']&&imageSha256!==options['image-sha256'])throw Error('Requested image SHA-256 does not match');
const input=options.source?fs.readFileSync(options.source):Buffer.from('my $n=0;while($n<10){$n++}print $n;');
const source={name:'step.pl',bytes:input};
const metadata={version:1,machine:'perl-computer',abi:image.abi,imageSha256,perl:JSON.parse(fs.readFileSync('reference-perl.json','utf8')).version};
const before=await import(pathToFileURL(path.resolve(options.before))),after=await import(pathToFileURL(path.resolve(options.after)));
const report={complete:false,node:process.version,imageSha256,sourceSha256:digest(input),sourceBytes:input.length,
  sourceFile:options.source??null,defaultSource:options.source?null:input.toString(),rounds,
  bundles:Object.fromEntries(['before','after'].map(key=>[key,{path:options[key],sha256:digest(fs.readFileSync(options[key]))}])),rows:[]};
fs.mkdirSync(path.dirname(output),{recursive:true});
const save=()=>fs.writeFileSync(output,JSON.stringify(report,null,2)+'\n');
const signatures=new Map();
for(let round=0;round<rounds;round++)for(const mode of ['compile','op','run'])for(const variant of round%2?['after','before']:['before','after']){
  const api=variant==='before'?before:after;
  const session=await api.ExecutionSession.create(metadata,imageText,[source],{maxTstates:200000000});
  if(session.inputs.length!==1||session.inputs[0].sha256!==report.sourceSha256)throw Error('Session changed source bytes');
  const started=performance.now();let stops=0;
  do{
    session.start(mode);while(session.status==='running')session.advance();stops++;
  }while(mode==='op'&&!session.machine.done);
  const ms=performance.now()-started;
  if(session.status!==(mode==='compile'?'paused':'normal'))throw Error(`${variant}/${mode} did not complete: ${session.status}`);
  const result=session.machine.result(),memory=session.machine.memory.snapshot();
  const hash=createHash('sha256');
  hash.update(JSON.stringify({result,inputPosition:session.machine.input.position,mapping:memory.mapping,writes:[...session.machine.writes]}));
  for(const page of memory.pages)hash.update(page.bytes);
  const signature=hash.digest('hex'),prior=signatures.get(mode);
  if(prior&&prior!==signature)throw Error('Before/after machine state mismatch for '+mode);
  signatures.set(mode,signature);
  const row={round,mode,variant,ms,tstates:result.state.tstates,status:session.status,stops,signature};
  report.rows.push(row);save();console.log(JSON.stringify(row));
}
const median=values=>{const sorted=values.toSorted((a,b)=>a-b),middle=Math.floor(sorted.length/2);return sorted.length%2?sorted[middle]:(sorted[middle-1]+sorted[middle])/2;};
report.summary=['compile','op','run'].map(mode=>{
  const a=median(report.rows.filter(r=>r.mode===mode&&r.variant==='before').map(r=>r.ms));
  const b=median(report.rows.filter(r=>r.mode===mode&&r.variant==='after').map(r=>r.ms));
  return {mode,beforeMedianMs:a,afterMedianMs:b,reductionPercent:(1-b/a)*100};
});
// This lookup is a small part of display refresh. Keep its absolute cost
// separate instead of presenting its isolated speedup as execution speed.
Object.freeze(image.symbols);for(const section of image.kernel.sections)Object.freeze(section.codeSymbols);
const positions=image.placements.flatMap(p=>[0,4,128,Math.max(0,p.bytes-1)].map(offset=>({page:p.firstPage+Math.floor(offset/4096),offset:offset%4096})));
const memory={locate:address=>positions[address%positions.length]},lookups=10000,lookupRows=[];
for(let i=0;i<positions.length;i++)if(JSON.stringify(before.locateCode(image,memory,i))!==JSON.stringify(after.locateCode(image,memory,i)))throw Error('Code-location mismatch');
for(let round=0;round<rounds;round++)for(const variant of round%2?['after','before']:['before','after']){
  const api=variant==='before'?before:after,started=performance.now();
  for(let i=0;i<lookups;i++)api.locateCode(image,memory,i%positions.length);
  lookupRows.push({round,variant,ms:performance.now()-started});
}
report.codeLocations={positions:positions.length,lookupsPerRun:lookups,rows:lookupRows};
report.complete=true;save();console.log(JSON.stringify(report.summary));
