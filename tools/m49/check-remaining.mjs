// Inventory of known differences. Mismatches are recorded, not removed from
// expected output or turned into successful compatibility assertions.
import fs from 'node:fs';
import {ExecutionSession} from '../../build/bank/tools.mjs';
import {reference} from '../m41/reference.mjs';
const text=fs.readFileSync('build/bank/runtime/image.json','utf8');
const metadata=JSON.parse(fs.readFileSync('build/bank/runtime/runtime.json'));
const warning='BEGIN {${^WARNING_BITS}="U" x 21;}';
const cases=Object.entries({
 'hook-converted':warning+'my $x="bad";$SIG{__WARN__}=sub {$x=7;};print $x+1,":",$x;',
 'hook-later':warning+'my $x="left";my $y="right";$SIG{__WARN__}=sub {$y=10;};print $x+$y;',
 void:warning+'42;print "ok";',once:warning+'$OnlyOnce=1;print "ok";',
 shadow:warning+'my $x;my $x;print "ok";',portable:warning+'print 0x100000000;',
 pack:warning+'print pack("C",300);',interpolation:warning+'my $x;print "<$x>";',
 index:warning+'my $s="abc";my $i="bad";print substr($s,$i,1);',element:warning+'my @a;print $a[0]+1;',
 'strict-multiple':'BEGIN {$^H |= 0x400;}print $undeclared_a,$undeclared_b;',
 'prototype-optional':'sub f($;$){scalar @_}print f(1),f(1,2);',
 'prototype-list':'sub f($@){scalar @_}print f(1,2,3);',
});
const rows=[];
for(const[name,code]of cases){const ref=reference('m49-'+name,code);const a=await ExecutionSession.create(metadata,text,[{name:'case.pl',bytes:Buffer.from(code)}],{maxTstates:220000000});a.start();while(a.status==='running')a.advance();const r=a.observe(),actual={status:r.status,exitCode:r.exitCode,stdout:r.stdout,stderr:r.stderr};const row={name,code,reference:ref,actual,equal:(ref.status===0)===(r.exitCode===0)&&ref.stdout===r.stdout&&ref.stderr===r.stderr};rows.push(row);process.stderr.write(name+' '+row.equal+'\n');}
const report={image:metadata.imageSha256,rows};fs.mkdirSync('build/m49',{recursive:true});fs.writeFileSync('build/m49/remaining-'+metadata.imageSha256.slice(0,8)+'.json',JSON.stringify(report,null,2)+'\n');console.log(JSON.stringify(report,null,2));
