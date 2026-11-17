import test from 'node:test';import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m41/reference.mjs';
for(const[name,body]of [
 ['single','my$p=chr(223);utf8::upgrade($p);for my$s("ss","SS","s","sss"){print $s=~/([$p])/i?length($1):0,":";}'],
 ['three','my$p=chr(64259);for my$s("ffi","FFI","ff","fi","fffi"){print $s=~/([$p])/i?length($1):0,":";}'],
 ['priority','my$p="s".chr(223);utf8::upgrade($p);for my$s("ss","s","sss"){print $s=~/([$p])/i?length($1):0,":";}'],
 ['backtrack','my$p="s".chr(223);utf8::upgrade($p);for my$s("ss","sss","ssss"){print $s=~/^([$p])s$/i?length($1):0,":";}'],
 ['repeat','my$p=chr(223);utf8::upgrade($p);for my$s("ss","sss","sssss"){print $s=~/^([$p]+)s$/i?length($1):0,":";}'],
 ['negated','my$p=chr(223);utf8::upgrade($p);for my$s("ss","s",chr(223)){print $s=~/([^$p])/i?length($1):0,":";}'],
 ['range','my$p=chr(223)."-".chr(223);utf8::upgrade($p);print "ss"=~/[$p]/i?1:0;my$q=chr(192)."-".chr(255);utf8::upgrade($q);print "ss"=~/[$q]/i?1:0;'],
 ['bytes','my$p=chr(223);for my$s("ss",chr(223)){print $s=~/[$p]/i?1:0;}utf8::upgrade($p);print "ss"=~/[$p]/i?1:0;'],
 ['adjacent','my$p=chr(223);utf8::upgrade($p);for my$s("ssx","ss","sx"){print $s=~/^[$p]x$/i?1:0;}'],
])test('M56 Unicode class fold '+name,async()=>{const p=reference('m56-class-'+name,body);assert.equal(p.status,0,p.stderr);const a=await ExecutionSession.create(metadata,imageText,[source(body)],{maxTstates:350000000});const r=run(a);assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);});
