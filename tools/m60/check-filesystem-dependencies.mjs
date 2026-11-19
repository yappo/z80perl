// Independent inputs exercise facilities reached (or mentioned later) by
// Cwd and File::Temp. The guest has its own medium, the host a fresh directory.
import fs from 'node:fs';
import path from 'node:path';
import {spawnSync} from 'node:child_process';
import {ExecutionSession, imageText, metadata, source, run} from '../../tests/bank-b6/fixture.mjs';
import {formatMedia} from '../m45/media.mjs';

const output = process.argv[2];
if (!output) throw Error('Usage: check-filesystem-dependencies.mjs OUTPUT');
const cases = [
  ['executable-missing', 'my $v = -x "missing"; print defined($v) ? 1 : 0;'],
  ['local-hash-slice', 'my %h=(a=>1); {local @h{"a","b"}=(2,3);print $h{a},$h{b};}print $h{a};'],
  ['backtick-syntax','sub unused { my $pwd_cmd = "pwd"; return `$pwd_cmd`; } print "ok";'],
  ['stat', 'my @s=stat("fixture"); print scalar(@s),":",$s[7];'],
  ['opendir', 'opendir(DIR,".") or die; my @names=readdir(DIR); closedir(DIR); print scalar grep {$_ eq "fixture"} @names;'],
  ['chdir', 'print CORE::chdir(".") ? 1 : 0;'],
  ['mkdir-rmdir', 'print mkdir("subdir",0700) ? 1 : 0;print -d "subdir" ? 1 : 0;print rmdir("subdir") ? 1 : 0;'],
  ['sysopen', 'my $fh;print sysopen($fh,"fixture",0) ? 1 : 0; close $fh;'],
];
fs.mkdirSync(path.dirname(output), {recursive:true});
const perl=path.resolve('build/m0/reference/perl-5.44.0');
const rows=[];
for(const [name,code] of cases){
  const cwd=fs.mkdtempSync(path.join(path.dirname(output),'fs-reference-'));
  fs.writeFileSync(path.join(cwd,'fixture'),'abc');fs.writeFileSync(path.join(cwd,'case.pl'),code);
  const ref=spawnSync(path.join(perl,'perl'),['-I'+path.join(perl,'lib'),'case.pl'],{cwd,encoding:'utf8',timeout:30000});
  if(ref.error||ref.signal)throw Error('Reference did not complete: '+name);
  const a=await ExecutionSession.create(metadata,imageText,[source(code)],{
    storageBytes:formatMedia([{name:'fixture',bytes:Buffer.from('abc')}]),maxTstates:180000000});
  const r=run(a);
  rows.push({name,code,reference:{stdout:ref.stdout,stderr:ref.stderr,exitCode:ref.status},
    actual:{stdout:r.stdout,stderr:r.stderr,exitCode:r.exitCode,status:r.status,tstates:r.tstates},
    match:r.stdout===ref.stdout&&r.stderr===ref.stderr&&r.exitCode===ref.status});
}
fs.writeFileSync(output,JSON.stringify({image:metadata.imageSha256,rows},null,2)+'\n');
