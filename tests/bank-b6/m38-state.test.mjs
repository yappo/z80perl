import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s,image} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m38/reference.mjs';
import {sourceLocation} from '../../web/source-location.mjs';
function at(m,label){const c=m.cpu.getState();return !c.queueDepth&&c.registers.pc===s[label]&&m.memory.locate(s[label]).page===image.kernel.symbolPages[label]+((s[label]>>>12)-2);}
for(const [name,code,label,phase] of [
 ['parse',String.raw`my $x=3;print eval '$x+2';`,'EVAL38_SEED_NEXT',1],
 ['run',String.raw`my $x=3;print eval '$x+2';`,'RUN32_NEXT',3],
 ['closure',String.raw`my $c=eval 'my $x=3;sub{++$x}';print $c->();`,'EVAL38_COMPLETE',4],
 ['replacement-parse',String.raw`my $s='a';$s =~ s/a/2+3/e;print $s;`,'REGEX38_EOF',1],
 ['replacement-eval',String.raw`my $x=2;my $s='a';$s =~ s/a/'$x++'/ee;print $s;`,'EVAL38_COMPLETE',4],
])test('M38 saves and resumes '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:100_000_000});a.start();
 a.machine.advance(100_000_000,m=>m.phase===phase&&at(m,label)&&(name!=='run'||m.memory.peekCpu(s.X32_MODULE,1)[0]===3));
 assert.equal(a.machine.done,false,label);a.pause();
 const b=await ExecutionSession.restore(metadata,imageText,await a.save());const first=run(a),second=run(b),ref=reference('snapshot-'+name,code);
 assert.equal(first.status,'normal',first.stderr);assert.equal(first.stdout,ref.stdout);assert.equal(first.stderr,ref.stderr);
 assert.equal(second.tstates,first.tstates);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());
 assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
for(const [name,code,label,space,phase] of [
 ['compile-environment',String.raw`print eval '2+3';`,'SEMANTIC38_EVAL_LOADED','V32_NAMESPACE',1],
 ['source',String.raw`print eval '2+3';`,'EVAL38_OPEN','BF_NAMESPACE',0],
 ['child-compiler',String.raw`print eval '2+3';`,'MODULE38_COMPILE_CHILD','CC32_NAMESPACE',0],
 ['child-execution',String.raw`my $x=2;print eval '$x';`,'EVAL38_SEED','X32_NAMESPACE',1],
 ['imported-binding',String.raw`my $x=2;print eval '$x';`,'EVAL38_CLONE_BINDING','B32_NAMESPACE',1],
 ['replacement-range',String.raw`my $s='a';$s =~ s/a/2+3/e;print $s;`,'REGEX38_SCANNED','VC_NAMESPACE',1],
])test('M38 allocation failure during '+name,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:70_000_000});a.start();
 a.machine.advance(70_000_000,m=>m.phase===phase&&at(m,label));assert.equal(a.machine.done,false,label);
 for(let i=0;i<4;i++)a.memory.write(s[space]+4+i,0);
 a.machine.run();assert.equal(a.machine.exitCode,7,JSON.stringify({fault:a.machine.fault,output:a.machine.result().stderr}));assert.equal(a.machine.fault,null);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
test('M38 generated source follows the executing unit and survives snapshot',async()=>{
 const code=String.raw`my $x=2;print eval "$x + 3;\n7";`,inputs=[source(code)];
 const a=await ExecutionSession.create(metadata,imageText,inputs,{maxTstates:60_000_000});
 let r;do{r=run(a,'op');}while(r.status==='paused'&&!r.generatedSource);
 assert.equal(r.status,'paused');assert.equal(r.generatedSource.name,'(eval 1)');assert.equal(r.generatedSource.text,'2 + 3;\n7');
 const where=sourceLocation(r,inputs);assert.equal(where.name,'(eval 1)');assert.equal(where.sourceIndex,null);assert(where.line>0);
 run(a,'boundary');const b=await ExecutionSession.restore(metadata,imageText,await a.save());assert.deepEqual(b.observe().generatedSource,a.observe().generatedSource);assert.equal(run(b).stdout,'7');
});
