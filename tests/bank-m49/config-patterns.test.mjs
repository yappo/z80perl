import test from 'node:test';import assert from 'node:assert/strict';
import {reference} from '../../tools/m36/reference.mjs';import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
// Config::Tiny 2.30 read_string patterns adapted for small inputs, 2026-10-30. Copyright 2002-2011 Adam Kennedy, Perl terms.
// https://fastapi.metacpan.org/v1/source/RSAVAGE/Config-Tiny-2.30/lib/Config/Tiny.pm
const cases=[
 ['pattern',String.raw`for my $s ('zero=0','name=alpha','broken') {print $s =~ /^\s*([^=]+?)\s*=\s*(.*?)\s*$/ ? "$1:$2|" : 'NO|';}`],
 ['default',String.raw`for ('zero=0','name=alpha','broken') {print /^\s*([^=]+?)\s*=\s*(.*?)\s*$/ ? "$1:$2|" : 'NO|';}`],
 ['split-shift',String.raw`sub f {foreach (split /(?:\015{1,2}\012|\015|\012)/, shift){print "<$_>"}}f("zero=0\nname=alpha\n");f('broken');`],
 ['comments',String.raw`for ('broken','zero=0','#yes',';yes','') {print /^\s*(?:\#|\;|$)/ ? 'yes|' : 'no|';}`],
 ['captures',String.raw`my $s='items[]=one';if($s =~ /^\s*([^=]+?)\s*=\s*(.*?)\s*$/){print '<',$1,':',$2,'>';print substr($1,-2) eq '[]'?'array':'scalar';my $k=substr $1,0,-2;print '<',$k,':',$2,'>';}`],
 ['pipeline',String.raw`my @lines=('zero=0','name=alpha','broken');for (@lines) {next if /^\s*(?:\#|\;|$)/;s/\s\;\s.+$//g;if(/^\s*\[\s*(.+?)\s*\]\s*$/){print 'S';next}if(/^\s*([^=]+?)\s*=\s*(.*?)\s*$/){print "$1:$2|";next}print 'bad|';}`],
];for(const[name,code]of cases)test('M49 configuration pattern '+name,async()=>{const ref=reference('m49-'+name,code);assert.equal(ref.status,0,ref.stderr);const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:250000000});const r=run(a);assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);});
