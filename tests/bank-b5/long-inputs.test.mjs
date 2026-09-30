import test, {after} from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {createHash} from 'node:crypto';
import {spawnSync} from 'node:child_process';
import {fixture,call,pause,owners,root,release,readU32} from './fixture.mjs';
const results=[],hash=b=>createHash('sha256').update(b).digest('hex');
const imageBytes=fs.readFileSync('build/bank/runtime/image.json');
const pad=(source,length)=>source+'\n#'+'.'.repeat(length-source.length-2);
const at=(offset,source)=>'#'+'.'.repeat(offset-2)+'\n'+source;
const inputs=[
 ...[4097,6801,8193,65537].map(n=>({name:'source-'+n,source:pad('my $n=7;print $n;',n),length:n})),
 {name:'keyword-crosses-page',source:at(4094,'print 9;')},
 {name:'name-crosses-page',source:at(4092,'$variable_cross=5;print $variable_cross;')},
 {name:'quote-opens-at-page-end',source:at(4089,'print "abcd";')},
 {name:'escape-crosses-page',source:at(4088,'print "\\n";')},
 {name:'q-delimiter-at-page-end',source:at(4088,'print q{abcd};')},
 {name:'crlf-crosses-page',source:'#'+'.'.repeat(4094)+'\r\nprint 1/0;',error:14},
 {name:'line-number-above-word',source:'\n'.repeat(65536)+'print 1/0;',error:14},
 {name:'pv-65537',source:'my $s=q{'+ 'a'.repeat(65536)+'Z};print $s;',outputBytes:65537},
];
for(const item of inputs)test(`Z80 parses original bytes: ${item.name}`,()=>{
 const name=item.name+'.pl',bytes=new TextEncoder().encode(item.source);
 if(item.length)assert.equal(bytes.length,item.length);
 const f=fixture([{name,bytes}],`${call('machine32_enter')}\n${call('input32_unit')}\nloaded:\nNOP\n${call('machine32_compile')}\nCALL machine32_execute\nLD (0xE818),A\nlive:\nNOP`,{pages:256,maxTstates:2_000_000_000});
 pause(f,'LOADED');const loaded=owners(f),unit=loaded.get('U32',root(f,'M32_UNIT')),sourceId=readU32(unit,24);assert.deepEqual(loaded.buffer(sourceId),bytes);assert.equal(Buffer.from(loaded.buffer(readU32(unit,28))).toString(),name);const loadedT=f.machine.cpu.getState().tstates;
 pause(f);assert.equal(f.memory.read(0xE818),item.error??0);const v=owners(f);assert.equal(readU32(v.get('U32',root(f,'M32_UNIT')),24),0);assert.ok(!v.all.get('BF').has(sourceId));
 const stdout=Buffer.from(f.machine.stdout),reference=spawnSync('build/m0/reference/perl-5.44.0/perl',['-Ibuild/m0/reference/perl-5.44.0/lib','-e',item.source],{encoding:'utf8',maxBuffer:2_000_000});
 assert.equal(reference.error,undefined);assert.equal(reference.status===0,!item.error);assert.equal(stdout.toString(),reference.stdout);if(item.outputBytes)assert.equal(stdout.length,item.outputBytes);
 // A non-boot fixture leaves the stopped context for inspection; explicitly
 // ask the Z80 diagnostic formatter in the separate location tests below.
 const state={source:item.source,name,sourceBytes:bytes.length,sourceSha256:hash(bytes),loadedTstates:loadedT,tstates:f.machine.cpu.getState().tstates,status:f.memory.read(0xE818),stdoutSha256:hash(stdout),stdoutBytes:stdout.length,reference:{status:reference.status,stdout:reference.stdout,stderr:reference.stderr}};
 if(item.error){const ex=v.contexts.find(x=>x.id===root(f,'M32_EXECUTION')),locationId=readU32(ex.state,0x20+20),location=v.get('T32',locationId);state.line=readU32(location,4);assert.equal(state.line,item.name==='line-number-above-word'?65537:2);}
 release(f);state.finalTstates=f.machine.cpu.getState().tstates;state.cpuStack=0xfffe-f.machine.minSp;state.finalFreePages=f.memory.read(f.symbols.MM_FREE_COUNT)|(f.memory.read(f.symbols.MM_FREE_COUNT+1)<<8);results.push(state);
 console.log(JSON.stringify({name,bytes:bytes.length,tstates:state.finalTstates,sourceSha256:state.sourceSha256}));
});
after(()=>{fs.mkdirSync('build/bank',{recursive:true});fs.writeFileSync('build/bank/b5-long-inputs.json',JSON.stringify({imageSha256:hash(imageBytes),count:results.length,expectedCount:inputs.length,results},null,2)+'\n');});
