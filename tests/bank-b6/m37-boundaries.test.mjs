import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {ExecutionSession,imageText,metadata,source,run,s} from './fixture.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
import {reference} from '../../tools/m37/reference.mjs';
const cases=[
 ['evaluated-replacement','print "before";my $s="a";$s =~ s/a/7/e;print $s;'],
 ['translate-unaligned','my $s=("a" x 4095)."bb".("a" x 4096)."c";my $t=substr($s,4094);my $n=($t =~ tr/b//d);print $n,":",length($t),":",substr($t,0,2),":",substr($t,-2);'],
 ['global-32bit',String.raw`my $s=pack("x65536")."ab";$s =~ /a/g;print(pos($s)&65535);$s =~ /\G(b)/gc;print ":",$1,":",(pos($s)&65535);`],
 ['substitute-page','my $s=pack("x4095")."abc";$s =~ s/abc/XYZ/;print substr($s,4094,4);'],
 ['substitute-32bit','my $s=pack("x65536")."abc";$s =~ s/abc/XYZ/;print substr($s,-3),":",(length($s)&65535);'],
 ['translate-32bit','my $s=pack("x65536")."abc";my $n=($s =~ tr/a-c/X-Z/);print substr($s,-3),":",$n;'],
 ['split-32bit','my @a=split /,/,pack("x65536").",abc";print scalar(@a),":",(length($a[0])&65535),":",$a[1];'],
 ['capture-page','my $s=pack("x4095")."abc";$s =~ /(abc)/;print $-[0],":",$+[1];'],
 ['many-substitutions','my $s="a" x 100;my $n=($s =~ s/(a)/X/g);print $n,":",length($s),":",$1;'],
];
for(const [name,code] of cases)test('M37 boundary '+name,async()=>{
 const ref=reference('boundary-'+name,code);assert.equal(ref.status,0,ref.stderr);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{maxTstates:2_000_000_000});const r=run(a);
 assert.equal(r.status,'normal',JSON.stringify({stderr:r.stderr,tstates:r.tstates,exit:r.exitCode}));assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
 fs.mkdirSync('build/m37/boundaries',{recursive:true});fs.writeFileSync('build/m37/boundaries/'+name+'.json',JSON.stringify({image:metadata.imageSha256,code,stdout:r.stdout,tstates:r.tstates})+'\n');
});
for(const code of ['print "before";my $s="a";$s =~ tr/z-a/X/;','print "before";"a" =~ s/a/X/;','print "before";"a" =~ tr/a/X/;','print "before";my $s="a";$s !~ s/a/X/r;'])test('M37 rejects unsupported/invalid source before execution: '+code,async()=>{
 const a=await ExecutionSession.create(metadata,imageText,[source(code)]);const r=run(a);assert.equal(r.status,'abnormal');assert.equal(r.stdout,'');
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
