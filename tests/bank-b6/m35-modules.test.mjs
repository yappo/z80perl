import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {measureCapacity} from '../../tools/bank/capacity.mjs';
const cases=[
 ['module-methods','use A ();my $x=bless {n=>7},"A";print $x->missing();$x=undef;print "E";', [['A.pm','package A;sub AUTOLOAD{print $AUTOLOAD;return $_[0]->{n}}sub DESTROY{print "D",$_[0]->{n}}1;']]],
 ['require-in-destroy','package A;sub DESTROY{require B;print B::value()}package main;my $x=bless {},"A";$x=undef;print "E";', [['B.pm','package B;sub value{7}1;']]],
 ['begin-release','use A ();print "E";', [['A.pm','package A;sub DESTROY{print "D"}BEGIN{my $x=bless {},"A";print "B"}1;']]],
 ['require-release','require A;print "E";', [['A.pm','package A;sub DESTROY{print "D"}my $x=bless {},"A";print "B";1;']]],
 ['nested-require','require A;print "E";', [['A.pm','package A;sub DESTROY{require B;print B::value()}my $x=bless {},"A";print "B";1;'],['B.pm','package B;sub value{7}1;']]],
 ['end-registration','package A;sub DESTROY{require B;print "D"}package main;{my $x=bless {},"A"}print "E";', [['B.pm','package B;END{print "N"}1;']]],
];
for(const [name,code,modules] of cases)test('M35 module integration: '+name,async()=>{
 const cwd=path.resolve('build/m35/reference',name);fs.mkdirSync(path.join(cwd,'lib'),{recursive:true});fs.writeFileSync(path.join(cwd,'case.pl'),code);
 for(const [n,text] of modules)fs.writeFileSync(path.join(cwd,'lib',n),text);
 const env=Object.fromEntries(Object.entries(process.env).filter(([k])=>!k.startsWith('PERL')));
 const ref=spawnSync(path.resolve('build/m0/reference/perl-5.44.0/perl'),['-Ilib','case.pl'],{cwd,env,encoding:'utf8',timeout:5000});assert.equal(ref.status,0,ref.stderr);
 const a=await ExecutionSession.create(metadata,imageText,[source(code),...modules.map(([n,text])=>({...source(text,'lib/'+n),kind:'module'}))],{maxTstates:150_000_000});
 const r=run(a);assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);measureCapacity(a.memory,s);
});
