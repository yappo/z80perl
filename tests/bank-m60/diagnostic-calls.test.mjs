import test from 'node:test';
import assert from 'node:assert/strict';
import {ExecutionSession, imageText, metadata, source, run, s} from '../bank-b6/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m41/reference.mjs';

const cases = [
  ['conditional-die', 'print 0 ? die("bad") : "ok";'],
  ['catch-list', 'eval {1 ? die("a","b\\n") : 3}; print $@;'],
  ['empty-die', 'eval {die()}; print $@;'],
  ['keyword-line', 'eval {die(\n "here"\n)}; print $@;'],
  ['warn-value', 'print warn("w\\n") + 2;'],
  ['nested', 'eval { die(warn("w\\n"), "x\\n") }; print $@;'],
  ['empty-warn', 'warn();print "end";'],
  ['warn-after-eval', 'eval { die "previous\\n" };\nwarn;\nprint $@;'],
  ['warn-empty-list', 'my @args; $@="previous"; print warn(@args), ":", $@;'],
  ['warn-zero', '$@=0;warn; $@="0";warn();'],
  ['warn-empty-error', '$@="";warn; $@=undef;warn(); $@=(1==2);warn;'],
  ['warn-glob-error', '$@=*STDOUT;warn;'],
  ['warn-text-hook', '$SIG{__WARN__}=sub { print $_[0] }; $@="oops";\nprint warn(), $@;'],
  ['warn-character-hook', '$SIG{__WARN__}=sub { print ord($_[0]),":",length($_[0]) }; $@=chr(256); warn;'],
  ['warn-object-hook', 'package E; sub PROPAGATE { die "unexpected" } package main; my $e=bless {},"E"; $@=$e; $SIG{__WARN__}=sub { print ref($_[0]); $_[0]->{n}=7 }; print warn(),$e->{n},$@->{n};'],
  ['warn-regex-reference', '$@=qr/foo/;warn;'],
  ['bare-operators', 'warn "a","b\\n";eval { die "x\\n" };print $@;'],
  ['core-qualified', 'eval {CORE::die ("full\\n")}; print $@;'],
];
for(const [name,code] of cases)test('diagnostic call '+name,async()=>{
  const p=reference('m60-diagnostic-'+name,code);
  const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:150000000});
  const r=run(a);
  assert.equal(r.stdout,p.stdout);
  assert.equal(r.stderr,p.stderr);
  assert.equal(r.exitCode,p.status);
  assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
