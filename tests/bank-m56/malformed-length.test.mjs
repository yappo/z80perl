import fs from 'node:fs';import path from 'node:path';import os from 'node:os';import {spawnSync} from 'node:child_process';import test from 'node:test';import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';import {formatMedia} from '../../tools/m45/media.mjs';
const perl=path.resolve('build/m0/reference/perl-5.44.0/perl');
for(const[name,bytes,prefix,suffix]of [
 ['truncated',[0x61,0xe3,0x81,0x62,255,10],'','print length($s);'],
 ['single-incomplete',[0xc2],'','print length($s);'],
 ['invalid-continuation',[0xe3,0x61,0x62],'','print length($s);'],
 ['continuation',[0x80,0x81,0x61],'','print length($s);'],
 ['c0',[0xc0,0x80],'','print length($s);'],
 ['valid',[0x61,0xc3,0xa9,0xe3,0x81,0x82],'','print length($s);'],
 ['off',[0x61,255],'BEGIN{${^WARNING_BITS}="";}','print length($s);'],
 ['hook',[0x61,255],'$SIG{__WARN__}=sub{print "W:",$_[0]};','print length($s),":",length($s);'],
 ['hook-mutation',[0x61,255],'',' $SIG{__WARN__}=sub{$s="changed";print "W:",$_[0]};print length($s),":",length($s);'],
 ['copy-cache',[0x61,255],'','print length($s);my$t=$s;print length($t),length($s);'],
 ['numeric-cache',[0x31,255],'$SIG{__WARN__}=sub{print "W:",$_[0]};','print length($s),":",0+$s,":",length($s);'],
 ['mutation-cache',[0x61,255],'','print length($s);$s="ab";utf8::upgrade($s);print length($s);'],
 ['core-hook',[0x61,255],'$SIG{__WARN__}=sub{print "W:",$_[0]};','my$f=\\&CORE::length;print $f->($s);'],
 ['core-fatal',[0x61,255],'','BEGIN{${^WARNING_BITS}="\\xff" x 21;}my$f=\\&CORE::length;eval{print $f->($s)};print $@;'],
 ['fatal',[0x61,255],'','BEGIN{${^WARNING_BITS}="\\xff" x 21;}eval{print length($s)};print $@;'],
 ['hook-die',[0x61,255],'$SIG{__WARN__}=sub{die "hook\\n"};','eval{print length($s)};print $@;'],
])test('M56 malformed UTF8 length '+name,async()=>{const dir=fs.mkdtempSync(path.join(os.tmpdir(),'m56-length-'));try{const data=Buffer.from(bytes),code=prefix+'open my$f,"<:utf8","bad";my$s=<$f>;'+suffix;fs.writeFileSync(dir+'/bad',data);const p=spawnSync(perl,['-e','#line 1 "case.pl"\n'+code],{cwd:dir});const a=await ExecutionSession.create(metadata,imageText,[source(code)],{storageBytes:formatMedia([{name:'bad',bytes:data}],{bytes:32768}),maxTstates:200000000});const r=run(a);assert.equal(r.exitCode===0,p.status===0,r.stderr);assert.equal(r.stdout,p.stdout.toString());assert.equal(r.stderr,p.stderr.toString());assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);}finally{fs.rmSync(dir,{recursive:true,force:true});}});
