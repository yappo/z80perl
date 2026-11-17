import test from 'node:test';import assert from 'node:assert/strict';
import fs from 'node:fs';import os from 'node:os';import path from 'node:path';import {spawnSync} from 'node:child_process';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {formatMedia,inspectMedia} from '../../tools/m45/media.mjs';import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const perl=path.resolve('build/m0/reference/perl-5.44.0/perl');
const cases=[
 ['standard-filenos','print fileno(STDIN),":",fileno STDOUT,":",fileno STDERR;'],
 ['fileno-close','open(my$f,"<","file");my$n=fileno($f);my$g=$f;print $n>=3?1:0,fileno($g)==$n?1:0;close($f);print defined(fileno($g))?1:0;'],
 ['dup-stdout','open(my$f,">&",\\*STDOUT) or die "dup\\n";print $f "A";close($f);print "B";'],
 ['dup-stderr','open(my$f,">&STDERR") or die "dup\\n";print $f "E";close($f);print STDERR "F";'],
 ['dup-numeric','$|=1;open(my$f,">&".fileno(STDOUT)) or die "dup\\n";print fileno($f)!=fileno(STDOUT)?1:0;print $f "X";'],
 ['dup-name','open(FH,">&","STDOUT") or die "dup\\n";print FH "N";close(FH);'],
 ['dup-file','open(my$f,"+<","file");my$o=select $f;$|=1;select $o;open(my$g,">&",$f) or die "dup\\n";$o=select $g;$|=1;select $o;print $f "X";print $g "Y";close($f);print $g "Z";close($g);'],
 ['seek-shared','open(my$f,"+<","file");open(my$g,"+<&",$f) or die "dup\\n";seek($f,2,0);print $g "Z";close($g);print $f "W";close($f);'],
 ['close-original','open(my$f,"<","file");open(my$g,"<&",$f) or die "dup\\n";close($f);read($g,my$x,2);print $x;close($g);'],
 ['close-duplicate','open(my$f,"<","file");open(my$g,"<&",$f) or die "dup\\n";close($g);read($f,my$x,2);print $x;close($f);'],
 ['reopen-failure','open(my$f,"<","file");print open($f,"<&",99999)?1:0,defined(fileno($f))?1:0;'],
 ['numeric-file','open(my$f,"<","file");open(my$g,"<&",fileno($f)) or die "dup";close$f;read($g,my$x,2);print $x;close$g;'],
 ['bad-descriptor','my$f;print open($f,">&",99999)?1:0,":",0+$!;'],
 ['closed-source','open(my$f,"<","file");close($f);print open(my$g,"<&",$f)?1:0,":",0+$!;'],
 ['same-target','open(my$f,"+<","file");print open($f,"+<&",$f)?1:0;print $f "Z";close($f);'],
];
for(const[name,code]of cases)test('M58 '+name,async()=>{
 const dir=fs.mkdtempSync(path.join(os.tmpdir(),'z80-m58-'));
 try{
 fs.writeFileSync(path.join(dir,'file'),'ABCDE');fs.writeFileSync(path.join(dir,'case.pl'),code);
 const ref=spawnSync(perl,['case.pl'],{cwd:dir,encoding:'utf8'});assert.equal(ref.status,0,ref.stderr);
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{storageBytes:formatMedia([{name:'file',bytes:Buffer.from('ABCDE')}]),maxTstates:250000000});const r=run(a);
 assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,ref.stdout);assert.equal(r.stderr,ref.stderr);
 assert.deepEqual(Buffer.from(inspectMedia(a.machine.storage.bytes).files.find(f=>f.name==='file').bytes),fs.readFileSync(path.join(dir,'file')));
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
 }finally{fs.rmSync(dir,{recursive:true,force:true});}
});
