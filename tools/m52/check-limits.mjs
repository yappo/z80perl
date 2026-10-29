// Record known compatibility gaps; differences are evidence, not passing tests.
import fs from 'node:fs';import path from 'node:path';import os from 'node:os';import {spawnSync} from 'node:child_process';
import {ExecutionSession} from '../../build/bank/tools.mjs';import {formatMedia,inspectMedia} from '../m45/media.mjs';
const lib=path.resolve('build/m0/reference/perl-5.44.0/lib'),perl=path.dirname(lib)+'/perl';
const imageText=fs.readFileSync('build/bank/runtime/image.json','utf8'),metadata=JSON.parse(fs.readFileSync('build/bank/runtime/runtime.json'));
const cases=[
 ['class-multiple-characters',String.raw`my$p=chr(223);utf8::upgrade($p);print "ss"=~/[$p]/i?1:0;`],
 ['non-scalar-output-warning',String.raw`open my$f,">:encoding(UTF-8)","out";print $f chr(0x110000).chr(0xd800);close$f;`],
 ['malformed-internal-utf8',String.raw`open my$f,"<:utf8","bad";my$s=<$f>;print length($s);`],
];const rows=[];
for(const [name,code]of cases){const dir=fs.mkdtempSync(path.join(os.tmpdir(),'z80perl-m52-gap-'));try{const bad=Buffer.from([0x61,0xe3,0x81,0x62,255,10]);fs.writeFileSync(dir+'/bad',bad);const p=spawnSync(perl,['-I'+lib,'-e','#line 1 "case.pl"\n'+code],{cwd:dir});const a=await ExecutionSession.create(metadata,imageText,[{name:'case.pl',bytes:Buffer.from(code)}],{storageBytes:formatMedia([{name:'bad',bytes:bad}],{bytes:32768}),maxTstates:400000000});a.start();while(a.status==='running')a.advance();const r=a.observe();rows.push({name,code,image:metadata.imageSha256,reference:{status:p.status,stdout:p.stdout.toString(),stderr:p.stderr.toString(),file:fs.existsSync(dir+'/out')?fs.readFileSync(dir+'/out').toString('hex'):null},z80:{status:r.status,exitCode:r.exitCode,tstates:r.tstates,stdout:r.stdout,stderr:r.stderr,file:inspectMedia(a.machine.storage.bytes).files.find(f=>f.name==='out')?.bytes&&Buffer.from(inspectMedia(a.machine.storage.bytes).files.find(f=>f.name==='out').bytes).toString('hex')}});process.stderr.write(name+' '+r.status+'\n');}finally{fs.rmSync(dir,{recursive:true,force:true});}}
fs.mkdirSync('build/m52',{recursive:true});fs.writeFileSync('build/m52/known-gaps.json',JSON.stringify(rows,null,2)+'\n');console.log(JSON.stringify(rows,null,2));
