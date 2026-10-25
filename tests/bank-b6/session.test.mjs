import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
const create=(input,options={})=>ExecutionSession.create(metadata,imageText,Array.isArray(input)?input:[source(input)],options);
function stable(machine){return {result:machine.result(),input:machine.input.snapshot(),memory:machine.memory.snapshot()};}

test('CLI and browser entry use identical byte input, output, termination and machine state',async()=>{
  const code='my $x=3;print $x+2;warn "ok\\n";';
  const a=await create(code);const observed=run(a);
  const target='build/bank/b6-cli-comparison.json';
  const cli=spawnSync(process.execPath,['tools/bank/cli.mjs','-e',code,'--report',target],{encoding:'utf8',timeout:120000});
  assert.equal(cli.status,0,cli.stderr);assert.equal(cli.stdout,observed.stdout);assert.equal(cli.stderr,observed.stderr);
  const saved=JSON.parse(fs.readFileSync(target));assert.deepEqual(saved,observed);
  const {ExecutionSession:BrowserSession}=await import('../../build/web/session.mjs');
  const browser=await BrowserSession.create(metadata,imageText,[source(code)]);run(browser);
  assert.deepEqual(browser.observe(),observed);
});

test('same source names retain distinct hashes and units across successful inputs and retained closure',async()=>{
  const a=await create([source('$n=4;sub old {++$n}'),source('print old();')]);const r=run(a);
  assert.equal(r.stdout,'5');assert.equal(r.status,'normal');assert.equal(r.input.associations.length,2);
  assert.notEqual(r.input.associations[0].unitId,r.input.associations[1].unitId);
  assert.notEqual(r.input.associations[0].sha256,r.input.associations[1].sha256);
  assert.equal(new Set(r.units.map(u=>u.id)).size,2);
  const before=a.associations.slice();a.onPhase({phase:1,tstates:a.machine.cpu.getState().tstates});assert.deepEqual(a.associations,before);
  const old=a.observe({unitId:r.input.associations[0].unitId});assert(old.ops.length>0);assert.equal(old.selectedUnit.name,'case.pl');
});

test('compile pause precedes execution, each OP step observes a new start, and one T-state advances exactly one',async()=>{
  const a=await create('print "a";print "b";');
  let r=run(a,'compile');assert.equal(r.phase,2);assert.equal(r.stdout,'');assert.equal(r.pauseReason,'compile');assert(r.ops.length>0);assert(r.compiler.parser);
  r=run(a,'op');const first=r.traceCount;assert.equal(first,1);assert.equal(r.pauseReason,'op');assert(r.execution);
  r=run(a,'op');assert.equal(r.traceCount,first+1);
  const time=r.tstates;r=run(a,'tstate');assert.equal(r.tstates,time+1);assert.equal(r.status,'paused');
  r=run(a);assert.equal(r.stdout,'ab');assert.equal(r.status,'normal');
});

for(const [label,code,status] of [['runtime failure','die "oops\\n";','abnormal'],['parse failure','my $n=;','abnormal'],['timeout','while(1){}','timeout']])test(label+' can be observed without changing machine or input',async()=>{
  // M39's numeric/runtime initialization makes 30M too short to reach error
  // completion. Keep the deliberate timeout case separate from this budget.
  const a=await create(code,{maxTstates:label==='timeout'?8_000_000:60_000_000});const r=run(a);assert.equal(r.status,status);
  const before=stable(a.machine);for(let i=0;i<3;i++)a.observe({raw:{kind:'cpu',address:0xe000}});assert.deepEqual(stable(a.machine),before);
  assert.equal(a.observe().snapshot.available,false);
});

test('arbitrary T-state observations have no bus effects, including active FIFO reads and partial OP writes',async()=>{
  const a=await create('my $n=3;print $n;',{sliceTstates:8191});a.start('run');let fifo=false,phase=false;
  while(a.status==='running'){
    a.advance();const m=a.machine;
    if(!fifo&&m.input.position>0&&m.input.position<m.input.bytes.length||!phase&&m.phase===3){
      if(m.phase===3)phase=true;else fifo=true;
      const before=stable(m);a.observe({raw:{kind:'physical',page:14,offset:0}});a.observe();assert.deepEqual(stable(m),before);
    }
  }
  assert(fifo&&phase);assert.equal(a.observe().stdout,'3');
});

test('power reset retains RAM bytes but resets CPU, input and display associations',async()=>{
  const a=await create('print "a";');run(a);const ram=a.machine.memory.peekPhysical(24),result=a.observe();
  a.reset();assert.equal(a.status,'ready');assert.equal(a.machine.cpu.getState().tstates,0);assert.equal(a.machine.input.position,0);assert.deepEqual(a.associations,[]);assert.deepEqual(a.machine.memory.peekPhysical(24),ram);
  assert.deepEqual(a.observe().units,[]);const again=run(a);assert.equal(again.stdout,result.stdout);assert.equal(again.tstates,result.tstates);
});

test('structural RAM minimum differs from Z80 dynamic allocation failure',async()=>{
  await assert.rejects(create('print 1;',{ramPages:16}),/structural minimum/);
  const a=await create('print 1;',{ramPages:17});const r=run(a);assert.equal(r.status,'abnormal');assert.equal(r.exitCode,s.MM_E_CAPACITY);assert(r.tstates>0);
});

test('incompatible runtime configuration is rejected before any CPU is created',async()=>{
  for(const change of [{abi:21},{version:2},{machine:'other'},{imageSha256:'0'.repeat(64)}])await assert.rejects(ExecutionSession.create({...metadata,...change},imageText,[source('print 1;')]));
  await assert.rejects(create('print 1;',{ramPages:32769}));await assert.rejects(create('print 1;',{maxTstates:0}));
  await assert.rejects(create([]));
});

test('CLI saves after compile at the next instruction boundary and resumes the same input',()=>{
  const saved='build/bank/b6-cli-snapshot.json',report='build/bank/b6-cli-restored.json';
  const first=spawnSync(process.execPath,['tools/bank/cli.mjs','-e','print "saved";','--compile','--save',saved],{encoding:'utf8',timeout:120000});assert.equal(first.status,0,first.stderr);assert.equal(first.stdout,'');
  const second=spawnSync(process.execPath,['tools/bank/cli.mjs','--restore',saved,'--report',report],{encoding:'utf8',timeout:120000});assert.equal(second.status,0,second.stderr);assert.equal(second.stdout,'saved');assert.equal(JSON.parse(fs.readFileSync(report)).status,'normal');
});

test('source byte identity has no old 4096-byte frontend limit; multiple installed RAM sizes work',async()=>{
  const suffix='\nprint "long";\n',code='#'+'a'.repeat(4097-1-Buffer.byteLength(suffix))+suffix;assert.equal(Buffer.byteLength(code),4097);
  for(const ramPages of [64,512]){const a=await create(code,{ramPages});const r=run(a);assert.equal(r.stdout,'long');assert.equal(r.status,'normal');assert.equal(r.capacity.ramPages,ramPages);assert.equal(r.input.sources[0].length,Buffer.byteLength(code));}
});

test('CLI reports timeout as failure even after the CPU emitted a zero exit byte',async()=>{
  const a=await create('print 1;');const complete=run(a),report='build/bank/b6-cli-timeout.json';
  const cli=spawnSync(process.execPath,['tools/bank/cli.mjs','-e','print 1;','--max-tstates',String(complete.tstates-1),'--report',report],{encoding:'utf8',timeout:120000});
  const r=JSON.parse(fs.readFileSync(report));assert.equal(r.status,'timeout');assert.equal(r.exitCode,0);assert.equal(cli.status,1);
});

test('CLI rejects a replaced ROM against the build manifest before execution',()=>{
  const dir=fs.mkdtempSync(path.join(os.tmpdir(),'z80perl-b6-rom-'));
  try{
    fs.mkdirSync(path.join(dir,'build/bank/runtime'),{recursive:true});
    const bad=JSON.parse(imageText);bad.pages[0].bytes[0]^=1;
    fs.writeFileSync(path.join(dir,'build/bank/runtime/image.json'),JSON.stringify(bad)+'\n');
    fs.writeFileSync(path.join(dir,'build/bank/runtime/runtime.json'),JSON.stringify(metadata));
    const cli=spawnSync(process.execPath,[path.resolve('tools/bank/cli.mjs'),'-e','print 1;'],{cwd:dir,encoding:'utf8',timeout:10000});
    assert.equal(cli.status,1);assert.equal(cli.stdout,'');assert.match(cli.stderr,/SHA-256 mismatch/);
  }finally{fs.rmSync(dir,{recursive:true,force:true});}
});
