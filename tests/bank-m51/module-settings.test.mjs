import fs from 'node:fs';import os from 'node:os';import path from 'node:path';import {spawnSync} from 'node:child_process';
import test from 'node:test';import assert from 'node:assert/strict';
import {ExecutionSession,imageText,metadata,source,run,s} from '../bank-b6/fixture.mjs';import {checkBankOwnership} from '../../tools/shared/bank-inspect.mjs';
test('M51 version bundle module return and scope',async()=>{
 const modules={'Modern.pm':'use v5.38;0;','Old.pm':'0;','Return.pm':'use v5.38;return 0;','Scoped.pm':'{use v5.38;return 0;}0;','Ended.pm':'{use v5.38;}0;','Nested.pm':'use v5.38;require Modern;0;'};
 const code='for my $name("Modern.pm","Old.pm","Return.pm","Scoped.pm","Ended.pm","Nested.pm"){my $v=eval{require $name};print $name,":",$v||0,":",length($@)>0?1:0,"\\n";}print eval(q(use v5.38; 0;))||0,"\\n";';
 const dir=fs.mkdtempSync(path.join(os.tmpdir(),'z80perl-m51-modules-'));
 try{for(const[n,c]of Object.entries(modules))fs.writeFileSync(path.join(dir,n),c);
 const p=spawnSync(path.resolve('build/m0/reference/perl-5.44.0/perl'),['-I'+dir,'-e',code]);assert.equal(p.status,0,p.stderr.toString());
 const a=await ExecutionSession.create(metadata,imageText,[source(code),...Object.entries(modules).map(([n,c])=>({...source(c,'lib/'+n),kind:'module'}))],{maxTstates:700000000});const r=run(a);assert.equal(r.exitCode,0,r.stderr);assert.equal(r.stdout,p.stdout.toString());assert.equal(r.stderr,p.stderr.toString());assert.deepEqual(checkBankOwnership(a.memory,s,{machineRoots:true}).problems,[]);
 }finally{fs.rmSync(dir,{recursive:true,force:true});}
});
