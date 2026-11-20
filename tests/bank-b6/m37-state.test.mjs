import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {measureCapacity} from '../../tools/bank/capacity.mjs';
import {reference} from '../../tools/m37/reference.mjs';
function at(m,label){const c=m.cpu.getState();return !c.queueDepth&&c.registers.pc===s[label]&&m.memory.locate(s[label]).page===image.kernel.symbolPages[label]+((s[label]>>>12)-2);}
for(const [name,code,label,mode] of [
 ['global','my $s="ab";while($s =~ /(.)/g){print $1,pos($s)}','REGEX37_ADVANCE',null],
 ['replacement','my $s="abc";$s =~ s/(.)/$1$1/g;print $s,$1;','RUN37_SUBSTITUTE_CONTINUE',null],
 ['replacement-array','my @a=("X","Y");my $s="ab";$s =~ s/./@a/g;print $s;','RUN37_SUBSTITUTE_CONTINUE',null],
 ['transliteration','my $s="aabb";$s =~ tr/a-z/A-Z/s;print $s;','TRANSLATE37_RUN_NEXT','translate'],
 ['split','my @a=split /([,:])/ ,"a,b:c";print join("|",@a);','SPLIT37_NEXT',null],
 ['offset-scope','"xa" =~ /(a)/;{"b" =~ /(b)/;print "ready"}print $-[0],$&;',null,null],
])test('M37 saves and resumes '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:180_000_000});a.start();
 a.machine.advance(180_000_000,m=>m.phase===3&&(label?at(m,label)&&(mode!=='translate'||m.memory.peekCpu(s.TR37_INDEX,1)[0]===2):m.memory.peekCpu(s.X32_OP,1)[0]===2&&Buffer.from(m.stdout).toString().endsWith('ready')));
 assert.equal(a.machine.done,false,label);a.pause();if(!label)run(a,'boundary');const capacity=measureCapacity(a.memory,s);
 if(!label)assert.equal(capacity.physical.wholePageKinds['file I/O scratch'],1);
 if(mode){assert.equal(a.observe().regex.mode,mode);assert.equal(a.memory.peekCpu(s.TR37_READ_VALID,1)[0],1);assert.equal(a.memory.peekCpu(s.TR37_WRITE_VALID,1)[0],1);}
 const b=await ExecutionSession.restore(metadata,imageText,await a.save());const first=run(a),second=run(b),ref=reference('snapshot-'+name,code);
 assert.equal(first.status,'normal',first.stderr);assert.equal(first.stdout,ref.stdout);assert.equal(first.stderr,ref.stderr);
 assert.equal(second.tstates,first.tstates);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());
 if(!label)assert.equal(measureCapacity(b.memory,s).physical.wholePageKinds['file I/O scratch']??0,0);
 assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
for(const [name,code,label,space,phase=3] of [
 ['pos','my $s="abc";pos($s)=1;','RUN37_POS','V32_NAMESPACE'],
 ['capture-offsets','"a" =~ /(a)/;','REGEX37_METADATA','V32_NAMESPACE'],
 ['replacement-state','my $s="a";$s =~ s/a/X/;','SUBSTITUTE37_SUBJECT','V32_NAMESPACE'],
 ['replacement-output','my $s="a";$s =~ s/a/X/;','SUBSTITUTE37_FINISH','V32_NAMESPACE'],
 ['transliteration-map','my $s="a";$s =~ tr/a/X/;','TRANSLATE37_DECODE','VC_NAMESPACE',1],
 ['transliteration-output','my $s="a";$s =~ tr/a/X/;','TRANSLATE37_LOAD_TABLE','BF_NAMESPACE'],
 ['split-field','my @a=split /,/,"a,b";','SPLIT37_NEXT','V32_NAMESPACE'],
])test('M37 allocation failure during '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:120_000_000});a.start();
 a.machine.advance(120_000_000,m=>m.phase===phase&&at(m,label));assert.equal(a.machine.done,false,label);assert.equal(a.machine.cpu.getState().registers.pc,s[label]);
 for(let i=0;i<4;i++)a.memory.write(s[space]+4+i,0);
 a.machine.run();assert.equal(a.machine.exitCode,7,JSON.stringify(a.machine.result()));assert.equal(a.machine.fault,null);
 assert.equal(a.memory.peekCpu(s.R36_ACTIVE_PAGE,2).every(b=>b===0),true);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
