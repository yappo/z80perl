import fs from 'node:fs';
import test from 'node:test';
import assert from 'node:assert/strict';
import {perl} from '../bank-runtime/fixture.mjs';
import {createBankMachine} from '../../tools/bank/run.mjs';
import {checkBankOwnership,inspectBankRecords,readU32 as u32} from '../../tools/shared/bank-inspect.mjs';
const prefix='my $s="abc";$s=$s."def";';
const sources=[
 prefix+'substr($s,1,2)="XY";print $s;',
 prefix+'my $r=\\$s;substr($s,1,2)="XY";print $$r;',
 prefix+'my $copy=$s;substr($s,1,2)="XY";print $s,$copy;',
 prefix+'my $copy=substr($s,0,4);substr($s,1,2)="XY";print $s,$copy;',
 prefix+'my $r=\\substr($s,1,2);my $copy=$$r;$$r="XY";print $s,$copy,$$r;',
 prefix+'my $r=\\substr($s,1,2);$$r="XY";$$r="PQ";print $s,$$r;',
 prefix+'my $r=\\substr($s,-2,1);$$r="X";$$r="Y";print $s,$$r;',
 prefix+'my $r=\\substr($s,1,99);$$r="VWXYZ";$s=$s."!";print $s,$$r;',
 prefix+'my $r=\\substr($s,2,-2);$$r="XY";$s=$s."!";print $s,$$r;',
 prefix+'my $r=\\substr($s,2);$$r="WXYZ";$s=$s."!";print $s,$$r;',
 prefix+'substr($s,0)=$s;print $s;',
 prefix+'substr($s,0,2)=substr($s,2,2);print $s;',
 prefix+'my $r=\\substr($s,1,4);substr($$r,1,2)="XY";print $s,$$r;',
 prefix+'substr($s,1,2)="Q";substr($s,1,1)="X";print $s;',
 prefix+'my $r=\\substr($s,6,0);$$r="";$$r="X";print $s,$$r;',
 prefix+'substr($s,1,2)=42;print $s;',
];
for(const source of sources)test('substring replacement preserves snapshots and alias semantics: '+source,()=>{
 const m=createBankMachine(image,source,{name:"case.pl",maxTstates:300_000_000,traceLimit:0});
 m.run();assert.equal(m.exitCode,0,JSON.stringify(m.result()));assert.equal(Buffer.from(m.stdout).toString(),perl(source));
 assert.deepEqual(checkBankOwnership(m.memory,image.kernel.symbols,{machineRoots:true}).problems,[]);
});
const image=JSON.parse(fs.readFileSync(process.env.BANK_IMAGE_PATH??'build/bank/runtime/image.json'));
for(const [length,offset,replacement] of [[6,1,'XY'],[4097,4095,'XY'],[65537,0,'Z'.repeat(65537)]])test(`exclusive substring buffer is retained across an equal-length write (${length})`,()=>{
 const source=`my $s=${JSON.stringify('a'.repeat(length))};$s=$s."";substr($s,${offset}${replacement.length>32767?'':','+replacement.length})=${JSON.stringify(replacement)};print $s;`;
 const s=image.kernel.symbols,events=[];let previous=-2;
 const targets=Object.fromEntries(['SUBSTR32_INPLACE_COMMIT','SUBSTR32_INPLACE_DONE'].map(name=>{
  const section=image.kernel.sections.find(x=>x.codeSymbols[name]!==undefined),address=s[name];
  return [address,{name,page:section.firstPage+Math.floor((address-section.origin)/4096)}];
 }));
 const m=createBankMachine(image,source,{name:'case.pl',maxTstates:300_000_000,traceLimit:0,observeBus:e=>{
  const target=targets[e.address];
  if(e.kind==='memory-read'&&m.pins.m1&&!m.pins.rfsh&&target&&e.page===target.page){
   if(e.tstates!==previous+1)events.push({name:target.name,buffer:u32(m.memory.peekCpu(s.P32_LEFT,4)),nextBuffer:u32(m.memory.peekCpu(s.BF_NAMESPACE+4,4))});
   previous=e.tstates;
  }
 }});
 m.run();assert.equal(m.exitCode,0,JSON.stringify(m.result()));assert.equal(Buffer.from(m.stdout).toString(),perl(source));
 assert.deepEqual(events.map(x=>x.name),['SUBSTR32_INPLACE_COMMIT','SUBSTR32_INPLACE_DONE']);
 assert.equal(events[0].buffer,events[1].buffer);assert.equal(events[0].nextBuffer,events[1].nextBuffer);
 const view=inspectBankRecords(m.memory,s);assert.deepEqual(Buffer.from(view.buffer(events[0].buffer)),Buffer.from(m.stdout));
 assert.deepEqual(checkBankOwnership(m.memory,s,{machineRoots:true}).problems,[]);
});
