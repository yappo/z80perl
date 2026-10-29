// Original sources are loaded from the virtual filesystem by Z80 code.
import fs from 'node:fs';import path from 'node:path';import os from 'node:os';import assert from 'node:assert/strict';import {createHash} from 'node:crypto';import {spawnSync} from 'node:child_process';
import {ExecutionSession} from '../../build/bank/tools.mjs';import {formatMedia,inspectMedia} from '../m45/media.mjs';import {checkBankOwnership} from '../shared/bank-inspect.mjs';
const tiny=fs.readFileSync('build/m53/reference/Config-Tiny-2.30/lib/Config/Tiny.pm');assert.equal(createHash('sha256').update(tiny).digest('hex'),'d4d9293855a91b436198b1f6dacd26d73d5e6d6f2c342ca21bf4ab6488d37496');
const files=[{name:'lib/Config/Tiny.pm',bytes:tiny},{name:'lib/strict.pm',bytes:fs.readFileSync('build/m0/reference/perl-5.44.0/lib/strict.pm')},{name:'input.ini',bytes:Buffer.from('zero=0\nempty=\n[section]\nname=alpha\nitems[]=one\nitems[]=two\n')}];
const code='use Config::Tiny ();my $c=Config::Tiny->read("input.ini");die Config::Tiny->errstr unless $c;print ref($c),"|",$c->{_}->{zero},"|",$c->{_}->{empty},"|",join(":",@{$c->{section}->{items}}),"\\n";$c->{section}->{name}="beta";$c->write("output.ini") or die $c->errstr;my $d=Config::Tiny->read("output.ini");print $d->{section}->{name},"\\n";my $bad=Config::Tiny->read_string("broken");print defined($bad)?"bad":Config::Tiny->errstr,"\\n";';
const dir=fs.mkdtempSync(path.join(os.tmpdir(),'z80perl-m49-config-'));try{
 for(const f of files){fs.mkdirSync(path.dirname(path.join(dir,f.name)),{recursive:true});fs.writeFileSync(path.join(dir,f.name),f.bytes);}fs.writeFileSync(dir+'/case.pl',code);
 const p=spawnSync(path.resolve('build/m0/reference/perl-5.44.0/perl'),['-Ilib','case.pl'],{cwd:dir});assert.equal(p.status,0,String(p.stderr));
 const imageText=fs.readFileSync('build/bank/runtime/image.json','utf8'),metadata=JSON.parse(fs.readFileSync('build/bank/runtime/runtime.json'));
 const a=await ExecutionSession.create(metadata,imageText,[{name:'case.pl',bytes:Buffer.from(code)}],{storageBytes:formatMedia(files,{bytes:1048576}),ramPages:512,maxTstates:1500000000});
 a.start();let next=200000000;while(a.status==='running'){a.advance();if(a.machine.cpu.getState().tstates>next){process.stderr.write('T-state '+a.machine.cpu.getState().tstates+'\n');next+=200000000;}}
 const r=a.observe(),output=inspectMedia(a.machine.storage.bytes).files.find(f=>f.name==='output.ini');
 const equal=r.exitCode===p.status&&r.stdout===String(p.stdout)&&r.stderr===String(p.stderr)&&output&&Buffer.from(output.bytes).equals(fs.readFileSync(dir+'/output.ini'));
 const report={image:metadata.imageSha256,code,tstates:r.tstates,status:r.status,exitCode:r.exitCode,stdout:r.stdout,stderr:r.stderr,output:output&&Buffer.from(output.bytes).toString(),reference:{stdout:String(p.stdout),stderr:String(p.stderr),output:fs.readFileSync(dir+'/output.ini','utf8')},equal:!!equal,ownership:checkBankOwnership(a.memory,a.image.kernel.symbols,{machineRoots:true}).problems};
 fs.mkdirSync('build/m49',{recursive:true});fs.writeFileSync('build/m49/config-tiny-'+metadata.imageSha256.slice(0,8)+'.json',JSON.stringify(report,null,2)+'\n');console.log(JSON.stringify(report,null,2));if(!equal)process.exitCode=1;
}finally{fs.rmSync(dir,{recursive:true,force:true});}
