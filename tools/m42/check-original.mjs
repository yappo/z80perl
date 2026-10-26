// Run unchanged pinned modules. Raw output is ignored under build/m42.
import fs from 'node:fs';
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
import {ExecutionSession} from '../../build/bank/tools.mjs';
import {reference} from './reference.mjs';
import {checkBankOwnership} from '../shared/bank-inspect.mjs';
const pin=JSON.parse(fs.readFileSync('docs/development/planning/post-m12/cpan-candidates.json')).modules[0];
const cal=fs.readFileSync('build/m21/reference/Class/Accessor/Lite.pm');
assert.equal(createHash('sha256').update(cal).digest('hex'),pin.sourceSha256);
const modules={'lib/Class/Accessor/Lite.pm':cal,...Object.fromEntries(['strict','warnings','Carp','Exporter','Exporter/Heavy'].map(n=>['lib/'+n+'.pm',fs.readFileSync('build/m0/reference/perl-5.44.0/lib/'+n+'.pm')]))};
const cases={
 normal:`package Demo;use Class::Accessor::Lite(new=>1,rw=>['n'],ro=>['r'],wo=>['w']);package main;my $a=Demo->new(n=>1,r=>8);print $a->n,":",$a->r,"\\n";$a->n(7);print $a->n,"\\n";$a->n(2,3);print join(':',@{$a->n}),"\\n";$a->w(9);print $a->{w},"\\n";my $b=Demo->new({n=>4,r=>5});print $b->n,":",$b->r,"\\n";`,
 errors:`package Demo;use Class::Accessor::Lite(new=>1,ro=>['r'],wo=>['w']);package main;my $a=Demo->new(r=>1);eval{$a->r(2)};print "ro:",$@;eval{$a->w};print "wo:",$@;print "continued\\n";`,
 unknown:`use warnings;eval q{use warnings "unknown_category";};print "error:",$@;eval q{use strict "unknown_tag";};print "strict:",$@;`,
 carp:'require Carp;print "loaded\\n";',
 exporter:'require Exporter;print "loaded\\n";',
 exporterHeavy:'require Exporter;require Exporter::Heavy;print "loaded\\n";',
};
cases.integration=cases.normal+`
eval {$a->r(2)}; print "ro:",$@;
eval {$a->w}; print "wo:",$@;
eval {Class::Accessor::Lite->import(rw=>7)};print "import:",$@;
print Carp::shortmess("short"),Carp::longmess("long");
eval q{use warnings "unknown_category";}; print "warnings:",$@;
eval q{use strict "unknown_tag";}; print "strict:",$@;
print "continued\\n";
`;
const name=process.argv[2]??'normal';assert.ok(name in cases,'Unknown case');
const code=cases[name],ref=reference('original-'+name,code,modules);
if(process.argv[3]==='reference'){console.log(ref);process.exit(0);}
const imageDirectory=process.env.M42_IMAGE_DIRECTORY??'build/bank/runtime';
const imageText=fs.readFileSync(imageDirectory+'/image.json','utf8'),metadata=JSON.parse(fs.readFileSync(imageDirectory+'/runtime.json'));
const inputs=Object.entries(modules).map(([name,bytes])=>({name,kind:'module',bytes}));inputs.push({name:'case.pl',bytes:Buffer.from(code)});
const maxTstates=Number(process.env.M42_MAX_TSTATES??(name==='integration'?8_000_000_000:3_000_000_000));
const restoreFile=process.env.M42_RESTORE;
const x=restoreFile?await ExecutionSession.restore(metadata,imageText,fs.readFileSync(restoreFile,'utf8')):
 await ExecutionSession.create(metadata,imageText,inputs,{ramPages:Number(process.env.M42_RAM_PAGES??512),maxTstates});
if(restoreFile){
 assert.deepEqual(x.inputs.map(i=>[i.name,i.kind,Buffer.from(i.bytes)]),inputs.map(i=>[i.name,i.kind??'run',Buffer.from(i.bytes)]),'Snapshot must belong to this unchanged original input');
 // Raising a development-run budget does not change CPU state or ROM.
 assert.ok(maxTstates>x.machine.cpu.getState().tstates,'New budget must exceed the saved position');
 x.options.maxTstates=maxTstates;x.machine.options.maxTstates=maxTstates;
}
const resumedAt=restoreFile?x.machine.cpu.getState().tstates:null;
// Preserve a resumable instruction boundary during long original-module runs.
// Snapshots stay in ignored build/ and remain tied to this exact image.
const prefix=`build/m42/original-${name}-${metadata.imageSha256.slice(0,8)}${restoreFile?'-resumed-'+resumedAt:''}`;
fs.mkdirSync('build/m42',{recursive:true});
let nextCheckpoint=(Math.floor((resumedAt??0)/1_000_000_000)+1)*1_000_000_000,slices=0;
x.start('run');
while(x.status==='running'){
 x.advance();
 if(x.status==='running'&&x.machine.cpu.getState().tstates>=nextCheckpoint){
  x.pause();x.start('boundary');while(x.status==='running')x.advance();
  if(x.status==='paused')fs.writeFileSync(prefix+'-checkpoint.json',await x.save());
  nextCheckpoint+=1_000_000_000;x.start('run');
 }
 if(++slices%10000===0){const p=x.observe();console.error(JSON.stringify({tstates:p.tstates,phase:p.phase,compiler:p.compiler&&{unit:p.compiler.unit,position:p.compiler.position,length:p.compiler.length,line:p.compiler.line},activeOp:p.activeOp}));}
}
const r=x.observe(),actual={status:r.status,exitCode:r.exitCode,stdout:r.stdout,stderr:r.stderr,tstates:r.tstates};
const equal=actual.stdout===ref.stdout&&actual.stderr===ref.stderr&&actual.status===(ref.status?'abnormal':'normal');
const result={name,imageSha256:metadata.imageSha256,ramPages:x.options.ramPages,maxTstates,resumedAt,code,reference:ref,actual,equal};
if(r.status==='normal')result.ownership={problems:checkBankOwnership(x.memory,x.image.kernel.symbols,{machineRoots:true}).problems};
fs.writeFileSync(prefix+'.json',JSON.stringify(result,null,2)+'\n');fs.writeFileSync(prefix+'-observation.json',JSON.stringify(r,null,2)+'\n');console.log(JSON.stringify(result,null,2));
