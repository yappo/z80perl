// Preserve the original module bytes; only the virtual filesystem is prepared.
import fs from 'node:fs';
import path from 'node:path';
import {createHash} from 'node:crypto';
import {ExecutionSession} from '../../build/bank/tools.mjs';
import {licensedTestFiles} from './test-media-notices.mjs';
import {formatMedia} from '../m45/media.mjs';
import {checkBankOwnership} from '../shared/bank-inspect.mjs';
const lib='build/m0/reference/perl-5.44.0/lib';
const names=['Scalar/Util.pm','List/Util.pm','XSLoader.pm','Exporter.pm','Exporter/Heavy.pm','strict.pm','warnings.pm','warnings/register.pm','Carp.pm'];
const files=names.map(n=>({name:'lib/'+n,bytes:fs.readFileSync(path.join(lib,n))}));
const text=fs.readFileSync('build/bank/runtime/image.json','utf8'),metadata=JSON.parse(fs.readFileSync('build/bank/runtime/runtime.json'));
const code='use Scalar::Util qw(blessed reftype refaddr weaken isweak);my$r=bless {},"A";my$w=$r;weaken($w);print blessed($r),":",reftype($r),":",refaddr($r)==refaddr($w)?1:0,":",isweak($w)?1:0;$r=undef;print ":",defined($w)?1:0,"\\n";';
const a=await ExecutionSession.create(metadata,text,[{name:'case.pl',bytes:Buffer.from(code)}],{ramPages:512,storageBytes:formatMedia(licensedTestFiles(files),{bytes:1048576}),maxTstates:2000000000});
a.start();let next=100000000;
while(a.status==='running'){a.advance();const t=a.machine.cpu.getState().tstates;if(t>=next){process.stderr.write('T-state '+t+'\n');next+=100000000;}}
const r=a.observe();
fs.mkdirSync('build/m59',{recursive:true});
const report={image:metadata.imageSha256,code,status:r.status,exitCode:r.exitCode,tstates:r.tstates,stdout:r.stdout,stderr:r.stderr,ownership:checkBankOwnership(a.memory,a.image.kernel.symbols,{machineRoots:true}).problems,files:files.map(f=>({name:f.name,sha256:createHash('sha256').update(f.bytes).digest('hex')}))};
fs.writeFileSync('build/m59/scalar-util.json',JSON.stringify(report,null,2)+'\n');
console.log(JSON.stringify(report,null,2));
