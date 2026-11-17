import fs from 'node:fs';import path from 'node:path';import os from 'node:os';import {spawnSync} from 'node:child_process';import test from 'node:test';import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';import {formatMedia,inspectMedia} from '../../tools/m45/media.mjs';
const lib=path.resolve('build/m0/reference/perl-5.44.0/lib'),perl=path.dirname(lib)+'/perl';
for(const[name,code]of [
 ['encoding','open my$f,">:encoding(UTF-8)","out";print $f chr(0x110000).chr(0xd800);close$f;'],
 ['utf8','open my$f,">:utf8","out";print $f chr(0x110000).chr(0xd800);close$f;'],
 ['nonchar','open my$f,">:utf8","out";print $f chr(0xfdd0).chr(0xffff).chr(0x10ffff);close$f;'],
 ['off','BEGIN{${^WARNING_BITS}="";}open my$f,">:encoding(UTF-8)","out";print $f chr(0x110000).chr(0xd800);close$f;'],
 ['hook','my$s=chr(0x110000).chr(0xd800);$SIG{__WARN__}=sub{$s="changed";print "W:",$_[0]};open my$f,">:encoding(UTF-8)","out";print $f "prefix",$s,"suffix";close$f;print $s;'],
 ['recursive','my$s=chr(0x110000);open my$f,">:utf8","out";$SIG{__WARN__}=sub{print $f chr(0xd800);print "W:",$_[0]};print $f $s;close$f;'],
 ['fatal','BEGIN{${^WARNING_BITS}="\\xff" x 21;}open my$f,">:utf8","out";eval{print $f chr(0x110000)};print $@;close$f;'],
 ['fatal-die-hook','BEGIN{${^WARNING_BITS}="\\xff" x 21;}$SIG{__DIE__}=sub{print "D:",$_[0]};open my$f,">:utf8","out";eval{print $f chr(0x110000)};print $@;close$f;'],
 ['hook-die','$SIG{__WARN__}=sub{die "hook\\n"};open my$f,">:encoding(UTF-8)","out";eval{print $f chr(0x110000)};print $@;close$f;'],
 ['separator','$SIG{__WARN__}=sub{print "W:",$_[0]};open my$f,">:encoding(UTF-8)","out";{local $,=chr(0xd800);print $f "a","b";}close$f;'],
])test('M56 Unicode output '+name,async()=>{const dir=fs.mkdtempSync(path.join(os.tmpdir(),'m56-output-'));try{const p=spawnSync(perl,['-I'+lib,'-e','#line 1 "case.pl"\n'+code],{cwd:dir});const a=await ExecutionSession.create(metadata,imageText,[source(code)],{storageBytes:formatMedia([],{bytes:32768}),maxTstates:300000000});const r=run(a);assert.equal(r.exitCode===0,p.status===0,r.stderr);assert.equal(r.stdout,p.stdout.toString());assert.equal(r.stderr,p.stderr.toString());assert.deepEqual(Buffer.from(inspectMedia(a.machine.storage.bytes).files.find(f=>f.name==='out').bytes),fs.readFileSync(dir+'/out'));assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);}finally{fs.rmSync(dir,{recursive:true,force:true});}});
