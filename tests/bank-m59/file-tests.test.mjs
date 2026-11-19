import test from 'node:test';import assert from 'node:assert/strict';import fs from 'node:fs';import os from 'node:os';import path from 'node:path';import {spawnSync} from 'node:child_process';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';import{formatMedia}from'../../tools/m45/media.mjs';import{checkBankOwnership}from'../../tools/shared/bank-inspect.mjs';
for(const[name,code]of [
 ['files','for my$p ("file","empty","dir","missing"){print -e $p?1:0,-f $p?1:0,-d $p?1:0,":";if(-f $p){print -s $p}print ";"}'],
 ['missing','print defined(-s "missing")?1:0,":",0+$!;'],
 ['slice','my$p="Zdir/innerZ";print -s substr($p,1,9),":",-f substr($p,1,9)?1:0;'],
 ['precedence','print not -f "missing" or -s "file";'],
 ['repeat','my$n=0;for(1..5){$n += -s "file";}print $n;'],
])test('M59 file tests '+name,async()=>{let dir=fs.mkdtempSync(path.join(os.tmpdir(),'z80-m59-'));try{fs.mkdirSync(path.join(dir,'dir'));let files=[{name:'file',bytes:Buffer.from('ABC')},{name:'empty',bytes:Buffer.alloc(0)},{name:'dir/inner',bytes:Buffer.from('12345')}];for(let f of files)fs.writeFileSync(path.join(dir,f.name),f.bytes);fs.writeFileSync(path.join(dir,'case.pl'),code);let p=spawnSync(path.resolve('build/m0/reference/perl-5.44.0/perl'),['case.pl'],{cwd:dir,encoding:'utf8'});assert.equal(p.status,0,p.stderr);let a=await ExecutionSession.create(metadata,imageText,[source(code)],{storageBytes:formatMedia(files),maxTstates:200000000});let r=run(a);assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,p.stdout);assert.equal(r.stderr,p.stderr);assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);}finally{fs.rmSync(dir,{recursive:true,force:true});}});
