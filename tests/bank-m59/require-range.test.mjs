import fs from 'node:fs';
import path from 'node:path';
import test from 'node:test';
import assert from 'node:assert/strict';
import {spawnSync} from 'node:child_process';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';
import {formatMedia} from '../../tools/m45/media.mjs';
import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
const cases=[
 ['chomp','my$p="./a.pm\n";chomp$p;require$p;print $INC{"./a.pm"},":",$p;'],
 ['offset','my$p=substr("xx./a.pmYY",2,6);require$p;print $INC{"./a.pm"};'],
 ['repeat','my$p=substr("xx./a.pmYY",2,6);require$p;require "./a.pm";print scalar(keys %INC);'],
 ['search','my$p=substr("xA.pmy",1,4);require$p;print $INC{"A.pm"};'],
 ['utf8-chomp','BEGIN{$^H|=8388608;}my$p="./é.pm\n";chomp$p;require$p;print "ok";'],
 ['utf8-offset','BEGIN{$^H|=8388608;}@INC=(".");my$p=substr("xé.pmy",1,4);require$p;print "ok";'],
];
for(const[name,code]of cases)test('M59 require filename range '+name,async()=>{
 const cwd=path.resolve('build/m59/require-range',name);fs.mkdirSync(path.join(cwd,'lib'),{recursive:true});
 const files=[{name:'a.pm',bytes:Buffer.from('print "loaded:";1;')},{name:'lib/A.pm',bytes:Buffer.from('print "searched:";1;')},{name:'é.pm',bytes:Buffer.from('print "unicode:";1;')}];
 for(const f of files)fs.writeFileSync(path.join(cwd,f.name),f.bytes);fs.writeFileSync(path.join(cwd,'case.pl'),code);
 const p=spawnSync(path.resolve('build/m0/reference/perl-5.44.0/perl'),['-Ilib','case.pl'],{cwd,encoding:'utf8'});if(p.error)throw p.error;
 const a=await ExecutionSession.create(metadata,imageText,[source(code)],{storageBytes:formatMedia(files),maxTstates:200000000}),r=run(a);
 assert.equal(r.exitCode,p.status,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);
 assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
});
