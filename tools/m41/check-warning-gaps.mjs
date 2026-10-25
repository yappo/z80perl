// Keep unsupported warning sites visible. This is an inventory, not a passing
// Perl-compatibility suite: each row retains both outputs and its equality.
import fs from 'node:fs';
import {createHash} from 'node:crypto';
import {PerlComputer,loadBankImage,ByteInput,encodeSources} from '../../build/bank/tools.mjs';
import {reference} from './reference.mjs';
const text=fs.readFileSync(process.argv[2]??'build/bank/runtime/image.json','utf8'),image=JSON.parse(text);
const prefix='BEGIN {${^WARNING_BITS}="U" x 21;}';
const cases={'hook-converted':'my $x="bad";$SIG{__WARN__}=sub {$x=7;};print $x+1,":",$x;','hook-later':'my $x="left";my $y="right";$SIG{__WARN__}=sub {$y=10;};print $x+$y;',void:'42;print "ok";',once:'$OnlyOnce=1;print "ok";',shadow:'my $x;my $x;print "ok";',portable:'print 0x100000000;',pack:'print pack("C",300);',interpolation:'my $x;print "<$x>";',index:'my $s="abc";my $i="bad";print substr($s,$i,1);',element:'my @a;print $a[0]+1;'};
const selected=process.argv[3];
if(selected && !(selected in cases))throw Error('Unknown warning example');
const rows=[];for(const [name,body]of Object.entries(cases)){if(selected&&name!==selected)continue;const code=prefix+body,ref=reference('gap-'+name,code);const m=new PerlComputer({memory:loadBankImage(image,{ramPages:256}),input:new ByteInput(encodeSources([{name:'case.pl',bytes:Buffer.from(code)}])),maxTstates:200_000_000,traceLimit:0});m.run();const r=m.result(),actual={status:r.termination,stdout:Buffer.from(r.stdout).toString(),stderr:Buffer.from(r.stderr).toString()};const row={name,code,reference:ref,actual,equal:actual.status===(ref.status?'abnormal':'normal')&&actual.stdout===ref.stdout&&actual.stderr===ref.stderr};rows.push(row);console.log(JSON.stringify(row));}
fs.mkdirSync('build/m41',{recursive:true});fs.writeFileSync(`build/m41/warning-gaps${selected?'-'+selected:''}.json`,JSON.stringify({imageSha256:createHash('sha256').update(text).digest('hex'),rows},null,2)+'\n');
