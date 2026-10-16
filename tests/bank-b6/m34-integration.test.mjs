import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m34/reference.mjs';

test('M34 public example agrees with fixed Perl and browser session',async()=>{
 const code=fs.readFileSync('examples/m34/inheritance.pl','utf8'),ref=reference('public-final',code);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)]),r=run(a);
 const {ExecutionSession:BrowserSession}=await import('../../build/web/session.mjs');
 const b=await BrowserSession.create(metadata,imageText,[source(code)]);
 assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(run(b),r);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
 console.log(JSON.stringify({example:'m34',imageSha256:metadata.imageSha256,tstates:r.tstates}));
});

test('M34 inheritance crosses registered module boundaries',async()=>{
 const code='use Parent ();use Child ();my $r=Child->new(4);print $r->value(),":",$r->isa("Parent");';
 const modules=[['Parent.pm','package Parent;sub new{my $c=shift;bless {value=>shift},$c}sub value{$_[0]->{value}}1;'],['Child.pm','package Child;our @ISA=("Parent");sub value{my $s=shift;return $s->SUPER::value()+1}1;']];
 const cwd=path.resolve('build/m34/reference/import');fs.mkdirSync(path.join(cwd,'lib'),{recursive:true});fs.writeFileSync(path.join(cwd,'case.pl'),code);
 for(const [name,text] of modules)fs.writeFileSync(path.join(cwd,'lib',name),text);
 const ref=spawnSync(path.resolve('build/m0/reference/perl-5.44.0/perl'),['-Ilib','case.pl'],{cwd,encoding:'utf8'});assert.equal(ref.status,0,ref.stderr);
 const a=await ExecutionSession.create(metadata,imageText,[source(code),...modules.map(([name,text])=>({...source(text,'lib/'+name),kind:'module'}))],{maxTstates:150_000_000});
 const r=run(a);assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
