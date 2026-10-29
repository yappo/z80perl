import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {formatMedia} from '../../tools/m45/media.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const perl=path.resolve('build/m0/reference/perl-5.44.0/perl');
const cases=[
 ['lines','print tell(DATA),"|";while(<DATA>){print $_,$.,";"}print eof(DATA);\n__DATA__\na\n0'],
 ['end','print scalar(<DATA>);\n__END__\nhello\n'],
 ['package','package A;print scalar(<DATA>);package main;print scalar(<A::DATA>);\npackage A;\n__DATA__\na\nb\n'],
 ['end-main','package A;print scalar(<main::DATA>);\n__END__\na\n'],
 ['seek','my $p=tell(DATA);print scalar(<DATA>),tell(DATA),"|";seek(DATA,$p,0);my $s;print read(DATA,$s,1),$s;print scalar(<DATA>);\n__DATA__\nabc\ndef\n'],
 ['close','print close(DATA),"|";print defined(readline(DATA))?"D":"U";\n__DATA__\nx'],
 ['module','require A;print scalar(<A::DATA>),tell(A::DATA),"|";delete $INC{"A.pm"};print scalar(<A::DATA>);',{'lib/A.pm':'package A;1;\n__DATA__\na\nb\n'}],
 ['module-end','require A;print defined(*A::DATA{IO})?"D":"U";',{'lib/A.pm':'package A;1;\n__END__\nx'}],
 ['eval','eval "package main;1;\\n__DATA__\\nreplacement";print scalar(<DATA>);\n__DATA__\noriginal\n'],
 ['long','local $/=undef;my $x=<DATA>;print length($x),":",tell(DATA);\n__DATA__\n'+'z'.repeat(5000)],
 ['reopen','print scalar(<DATA>);open(DATA,"<","other");print scalar(<DATA>);close(DATA);\n__DATA__\nsource\n',{'other':'file\n'}],
 ['package-io','package A;open(IN,"<","other");print scalar(<IN>);close(IN);',{'other':'file\n'}],
];
for(const [name,code,files={}]of cases)test('M48 DATA '+name,async()=>{
 const dir=fs.mkdtempSync(path.join(os.tmpdir(),'z80perl-m48-data-'));
 try{
  for(const[n,data]of Object.entries(files)){fs.mkdirSync(path.dirname(path.join(dir,n)),{recursive:true});fs.writeFileSync(path.join(dir,n),data);}
  fs.writeFileSync(path.join(dir,'case.pl'),code);
  const p=spawnSync(perl,['-Ilib','case.pl'],{cwd:dir});assert.equal(p.status,0,String(p.stderr));
  const a=await ExecutionSession.create(metadata,imageText,[source(code)],{storageBytes:formatMedia(Object.entries(files).map(([name,text])=>({name,bytes:Buffer.from(text)}))),maxTstates:400000000});
  const r=run(a);assert.equal(r.status,'normal',JSON.stringify({stderr:r.stderr,exit:r.exitCode,stdout:r.stdout,tstates:r.tstates}));
  assert.equal(r.stdout,p.stdout.toString());assert.equal(r.stderr,p.stderr.toString());assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
 }finally{fs.rmSync(dir,{recursive:true,force:true});}
});
