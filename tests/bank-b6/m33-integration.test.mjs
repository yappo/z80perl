import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m33/reference.mjs';

test('M33 public example agrees with fixed Perl and browser session',async()=>{
 const code=fs.readFileSync('examples/m33/symbols-forwarding.pl','utf8'),ref=reference('public-final',code);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)]),r=run(a);
 const {ExecutionSession:BrowserSession}=await import('../../build/web/session.mjs');
 const b=await BrowserSession.create(metadata,imageText,[source(code)]);
 assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(run(b),r);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
 console.log(JSON.stringify({example:'m33',imageSha256:metadata.imageSha256,tstates:r.tstates}));
});
test('M33 module import shares data slots and CODE with a forwarding sub',async()=>{
 const code='use Bridge;sub forward{goto &add}print forward($value,2),":",join(",",@items),":",$options{x},":",$Bridge::value;';
 const module='package Bridge;our $value=3;our @items=(4,5);our %options=(x=>6);sub add{$_[0]+=$_[1];return $_[0]}sub import{my $caller=caller;for my $name(qw(value items options add)){*{$caller."::".$name}=*{"Bridge::".$name}}}1;';
 const cwd=path.resolve('build/m33/reference/import');fs.mkdirSync(path.join(cwd,'lib'),{recursive:true});
 fs.writeFileSync(path.join(cwd,'case.pl'),code);fs.writeFileSync(path.join(cwd,'lib/Bridge.pm'),module);
 const ref=spawnSync(path.resolve('build/m0/reference/perl-5.44.0/perl'),['-Ilib','case.pl'],{cwd,encoding:'utf8'});
 assert.equal(ref.status,0,ref.stderr);
 const a=await ExecutionSession.create(metadata,imageText,[source(code),{...source(module,'lib/Bridge.pm'),kind:'module'}],{maxTstates:150_000_000});
 const r=run(a);assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
test('M33 saves and releases the missing-function diagnostic name',async()=>{
 const code='my $n="P::missing";eval{$n->()};print "ready";print $@;';
 const a=await ExecutionSession.create(metadata,imageText,[source(code)]);a.start();
 a.machine.advance(100_000_000,m=>Buffer.from(m.stdout).toString()==='ready');assert.equal(a.machine.done,false);a.pause();run(a,'boundary');
 const b=await ExecutionSession.restore(metadata,imageText,await a.save());
 const first=run(a),second=run(b),ref=reference('error-snapshot',code);
 assert.equal(first.status,'normal',first.stderr);assert.equal(first.stdout,ref.stdout);assert.equal(first.stderr,ref.stderr);
 assert.equal(second.tstates,first.tstates);assert.deepEqual(b.memory.snapshot(),a.memory.snapshot());
 assert.deepEqual(checkBankOwnership(b.memory,s,{machineRoots:true}).problems,[]);
});
