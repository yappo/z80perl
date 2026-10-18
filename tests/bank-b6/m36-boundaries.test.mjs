import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m36/reference.mjs';
const cases=[
 ['subject-page','my $s=pack("x4095")."abc";print $s =~ /(abc)\\z/?$1:"no";'],
 ['subject-32bit','my $s=pack("x65536")."abc";print $s =~ /(abc)\\z/?$1:"no";'],
 ['pattern-page','my $p=pack("A4095","")."(a)";my $r=qr/$p/x;print "a" =~ $r?$1:"no";'],
 ['pattern-32bit','my $p=pack("A65536","")."(a)";my $r=qr/$p/x;print "a" =~ $r?$1:"no";'],
 ['public',fs.readFileSync('examples/m36/regular-expressions.pl','utf8')],
];
for(const [name,code] of cases)test('M36 boundary '+name,async()=>{
 const ref=reference('boundary-'+name,code);assert.equal(ref.status,0,ref.stderr);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:2_000_000_000});const r=run(a);
 assert.equal(r.status,'normal',JSON.stringify({stderr:r.stderr,tstates:r.tstates,exit:r.exitCode}));assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
 fs.mkdirSync('build/m36/boundaries',{recursive:true});fs.writeFileSync('build/m36/boundaries/'+name+'.json',JSON.stringify({image:metadata.imageSha256,code,stdout:r.stdout,tstates:r.tstates,ramPages:r.capacity.ramPages})+'\n');
});
for(const code of ['print "before";my $r=qr/(/;','print "before";my $1=7;','print "before";my $r=qr/a/xx;'])test('M36 rejects invalid source before execution: '+code,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)]);const r=run(a);assert.equal(r.status,'abnormal');assert.equal(r.stdout,'');assert.match(r.stderr,/unsupported/);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
test('M36 dynamic invalid pattern is catchable and preserves prior capture',async()=>{
 const code='"a" =~ /(a)/;my $p="(";eval{"a" =~ $p};print length($@)>0?1:0,":",$1;';
 const a=await ExecutionSession.create(metadata,imageText,[source(code)]);const r=run(a);assert.equal(r.status,'normal',r.stderr);assert.equal(r.stdout,'1:a');assert.equal(r.stderr,'');
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
