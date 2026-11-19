import fs from 'node:fs';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {formatMedia} from '../../tools/m45/media.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {prepareRunner,restoreForTest} from '../../tools/m59/preloaded-runner.mjs';
test('M59 prepared runner restores isolated Perl state and accepts only new stdin',async()=>{
 const wrapper='unshift @INC,".";our$seed=5;print "boot\\n";my$p=<STDIN>;chomp$p;require$p;die$@ if length$@;';
 const files=[{name:'t/a.pl',bytes:Buffer.from('print __FILE__,":",++$seed,"\\n";END{print "end\\n"}')},{name:'t/b.pl',bytes:Buffer.from('print $seed,"\\n";')}];
 const options={ramPages:256,maxTstates:200000000,storageBytes:formatMedia(files,{bytes:65536})};
 const a=await ExecutionSession.create(metadata,imageText,[source(wrapper,'runner.pl')],options),saved=await prepareRunner(a,{checkpointEvery:0});
 assert.equal(a.machine.stdin.position,0);const memory=a.memory.snapshot();
 const cwd=path.resolve('build/m59/runner-reference');fs.mkdirSync(cwd,{recursive:true});
 fs.writeFileSync(path.join(cwd,'runner.pl'),wrapper);fs.mkdirSync(path.join(cwd,'t'),{recursive:true});for(const f of files)fs.writeFileSync(path.join(cwd,f.name),f.bytes);
 for(const name of ['t/a.pl','t/b.pl']){
  const p=spawnSync(path.resolve('build/m0/reference/perl-5.44.0/perl'),['runner.pl'],{cwd,input:name+'\n',encoding:'utf8'});if(p.error)throw p.error;
  const b=await restoreForTest(metadata,imageText,saved,name);
  assert.deepEqual(b.memory.snapshot(),memory);const r=run(b);
  const cold=await ExecutionSession.create(metadata,imageText,[source(wrapper,'runner.pl')],{...options,stdinBytes:Buffer.from(name+'\n')}),q=run(cold);
  assert.equal(r.exitCode,p.status,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
  assert.equal(q.exitCode,r.exitCode);assert.equal(q.stdout,r.stdout);assert.equal(q.stderr,r.stderr);assert.equal(q.tstates,r.tstates);assert.deepEqual(cold.memory.snapshot(),b.memory.snapshot());
  assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
 }
 await assert.rejects(restoreForTest(metadata,imageText,saved,'a.pl\nb.pl'));
});
